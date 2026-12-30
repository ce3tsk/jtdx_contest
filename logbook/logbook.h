// This source code file was last time modified by Arvo ES1JA on January 5th, 2019
// All changes are shown in the patch file coming together with the full JTDX source code.
// Changed since for JTDX_contest by Tihomir Sokcevic CE3TSK; those changes are marked CE3TSK.

/*
 * From an ADIF file and cty.dat, get a call's DXCC entity and its worked before status
 * VK3ACF July 2013
 */

#ifndef LOGBOOK_H
#define LOGBOOK_H


#include <QString>
#include <QFont>

#include "countrydat.h"
#include "adif.h"

class QDir;

class LogBook
{
public:
    /* CE3TSK: logFileName selects which ADIF this logbook reads - the normal log or a
       contest's own. sharedCountries lets a second logbook borrow the first's country
       database instead of parsing cty.dat (344 KB) a second time; null means own it.
       translatedCountryNames picks the UI-language country names over the English ones; it only
       matters when this logbook owns its country data. An empty logFileName gives an empty book (2026-11-22). */
    void init(const QString mycall,const QString mygrid,const QString mydate,
              QString const& logFileName, CountryDat* sharedCountries = nullptr,
              bool translatedCountryNames = false);
    CountryDat* countryData ();   /* CE3TSK: to share with a contest logbook */
    QList<contest_score::Qso> contestQsos ();   /* CE3TSK: for the contest score */
    /* CE3TSK 2026-12-29 (TODO.md 3.-445): the DMC WW FT8's log, before init (), see adif.h; matchDXCC () then asks the DXCC entity */
    void validQsosOnly (bool on) {_validQsosOnly = on; _log.validQsosOnly (on);}
    QString countedCountry (QString const& country) {return _validQsosOnly ? countries ().dxcc (country) : country;}   // the country such a log counts
    /* CE3TSK 2026-11-22 (TODO.md 3.-280, the operator): for the book beside the confirmations (Club Log's LoTW QSLs) -
       they judge only the QSOs they can hold. Club Log has only what its LoTW Sync fetched, by hand now and then, so the
       newest confirmed QSO's day is as far as they surely reach: every QSO of `log` from that day on is taken HERE, in
       this book of its own, as confirmed for now, and the caller adds each QSO logged from now on (addAsWorked) - else a
       LoTW user just worked would count as new again. Apart from `confirmations` (D12): a QSO confirmed for now is no
       LoTW confirmation - the violet tier counts it, the LoTW-confirmed colour does not. Returns that day; "" when
       `confirmations` holds no QSO, and then nothing is taken (no confirmations count as none). */
    QString takePending (LogBook& confirmations, LogBook& log);
    /* CE3TSK 2026-11-22 (TODO.md 3.-280, the operator: "add up both LotW confirmation sources"): every QSO of `other`
       added here as worked (Club Log's confirmations and QRZ.com's in one book); the number added */
    int addAll (LogBook& other);
    /* CE3TSK 2026-12-19 (TODO.md 3.-399, the operator: "the downloaded lotw confirmed QSOs also get marked as worked in
       JTDX_contest installations that do not have the complete adif file"): every QSO of `confirmations` that `log` does not
       hold added here (ADIF::addMissing), the number added; and alsoWorked () - this book's worked questions (the match
       functions) answered by `also` too: m_logBook's by the confirmations its file lacks. Never a contest log's. */
    int takeMissing (LogBook& confirmations, LogBook& log);
    void alsoWorked (LogBook* also);
    void matchCQZ(/*in*/ const QString call,
              /*out*/ QString &countryName,
                      bool &WorkedBefore,
                      bool &WorkedBeforeBandMode,
               /*in*/ double dialFreq=0,
                      const QString mode="");
    void matchITUZ(/*in*/ const QString call,
              /*out*/ QString &countryName,
                      bool &WorkedBefore,
                      bool &WorkedBeforeBandMode,
               /*in*/ double dialFreq=0,
                      const QString mode="");
    void matchDXCC(/*in*/ const QString call,
              /*out*/ QString &countryName,
                      bool &WorkedBefore,
                      bool &WorkedBeforeBandMode,
               /*in*/ double dialFreq=0,
                      const QString mode="");
    void matchGrid(/*in*/ const QString gridsquare,
              /*out*/ bool &WorkedBefore,
                      bool &WorkedBeforeBandMode,
               /*in*/ double dialFreq=0,
                      const QString mode="",
                      /* CE3TSK: WW Digi contest - match on the 2 character field, the
                         contest multiplier, instead of the 4 character square */
                      bool fieldOnly=false);
    /* CE3TSK 2026-10-03, Worked All States: has the state of this grid square been worked - at all, and on the band of
       dialFreq - by a station of the entity with this cty.dat master prefix ("K", "KL", "KH6")? The caller has the
       prefix already (getDXCC's second field), so the call is not looked up twice (review). Only a US entity has a
       state to ask about - in a square of a single state, or in a shared one when the call's licence is in one of its
       states (us_states::clearState); for any other both answers are true, so nothing is marked. */
    QString matchState(QString const& masterPrefix, QString const& call, QString const& grid, bool &WorkedBefore,
                       bool &WorkedBeforeBand, double dialFreq = 0,
                       QString const& mode = {});   // the state it judged, "" when none (review: so it is worked out once)
                                                    // WorkedBeforeBand: on dialFreq's band and/or in mode, whichever is given
    /* CE3TSK 2026-10-03: the state of the call's US licence (CountryDat::licenseState), "" when it has none */
    QString licenseState (QString const& call) {return countries ().licenseState (call);}
    bool isContestMember (QString const& call) {return countries ().isMember (call);}   /* CE3TSK 2026-11-04: the YBDXPI members */
    bool isDmcStation (QString const& call) {return countries ().isDmcStation (call);}   /* (2026-12-29, TODO.md 3.-446) */
    bool isDmcMember (QString const& call) {return countries ().isDmcMember (call);}   /* CE3TSK 2026-12-29: the Digital Modes Club's */
    void matchPX(/*in*/ const QString call,
              /*out*/ QString &countryName,
                      bool &WorkedBefore,
                      bool &WorkedBeforeBandMode,
               /*in*/ double dialFreq=0,
                      const QString mode="");
    void matchCall(/*in*/ const QString call,
              /*out*/ QString &countryName,
                      bool &WorkedBefore,
                      bool &WorkedBeforeBandMode,
               /*in*/ double dialFreq=0,
                      const QString mode="");
    void getDXCC(/*in*/ const QString call,
              /*out*/ QString &countryName);
    void getLOTW(/*in*/ const QString call,
              /*out*/ QString &lotw);
    void addAsWorked(const QString call, const QString band, const QString mode, const QString date, const QString gridsquare, const QString name);
    bool getData(/*in*/ const QString call,
              /*out*/ QString &gridsquare,
              /*out*/ QString &name);
    int get_qso_count(const QString mod="");
private:
   CountryDat _countries;
   CountryDat* _shared = nullptr;                        /* CE3TSK */
   CountryDat& countries () { return _shared ? *_shared : _countries; }
   ADIF _log;
   bool _validQsosOnly = false;   /* CE3TSK 2026-12-29 */
};

#endif // LOGBOOK_H

