// This source code file was last time modified by Arvo ES1JA on January 29th, 2017
// All changes are shown in the patch file coming together with the full JTDX source code.
// Changed since for JTDX_contest by Tihomir Sokcevic CE3TSK; those changes are marked CE3TSK.

/*
 * Reads an ADIF log file into memory
 * Searches log for call, band and mode
 * VK3ACF July 2013
 */


#ifndef __ADIF_H
#define __ADIF_H

#if defined (QT5)
#include <QList>
#include <QString>
#include <QMultiHash>
#else
#include <QtGui>
#endif
#include "contestscore.h"
#include "countrydat.h"

class QDateTime;

class ADIF
{
    public:
        void init(QString filename);
        void init(QString filename, CountryDat* countries);
        void load(const QString mycall,const QString mygrid,const QString mydate);
        void add(const QString call, const QString band, const QString mode, const QString date, const QString gridsquare, const QString name);
        bool match(const QString call, const QString band="", const QString mode="");
        bool matchPx(const QString call, const QString band="", const QString mode="");
        bool getData(const QString call, QString &gridsquare, QString &name);
        bool matchCqz(const QString Cqz, const QString band="", const QString mode="");
        bool matchItuz(const QString Ituz, const QString band="", const QString mode="");
        bool matchCountry(const QString countryName, const QString band="", const QString mode="");
        bool matchGrid(const QString gridsquare, const QString band="", const QString mode="");
        /* CE3TSK: WW Digi contest - the multiplier is the 2 character Maidenhead field, so
           it needs its own index. It cannot be answered from the grid hashes, which are
           keyed by the 4 character square. */
        bool matchField(const QString field, const QString band="", const QString mode="");
        /* CE3TSK 2026-10-03: Worked All States - a two-letter state, worked at all or on a band. Only a US entity's
           QSO counts, in a square of a single state, or in a shared one for the state of the call's licence when that is
           one of the square's (us_states::clearState) - otherwise a shared square counts for none. */
        bool matchState(QString const& state, QString const& band = "", QString const& mode = "") const;   // CE3TSK 2026-10-04: and per mode
        QList<QString> getCallList();
        /* CE3TSK: contest scoring (contestscore.h). This log holds only contest QSOs: all of them,
           the oldest first for each call, for the score to tell which count. */
        QList<contest_score::Qso> contestQsos () const;
        /* CE3TSK 2026-12-29 (TODO.md 3.-445): a contest where a station counts once whatever the band (the DMC WW FT8), set before load ():
           only a QSO the score counts (contest_score::counted ()) marks its call, country and square as worked. A repeat on another band
           brings no multiplier, and marked it would hide a real one there; a QSO with no square or on a band the contest does not use
           scores nothing, and marked it would hide the station's first valid one (the code review). The country is the DXCC one. */
        void oncePerContest (bool on) {_oncePerContest = on;}
        /* CE3TSK 2026-11-22 (TODO.md 3.-280): the newest QSO's day as QSO_DATE gives it ("yyyyMMdd"), "" for none; and
           every QSO of `from` on that day or later added here, as add () adds one (the number added) */
        QString newestDate () const;
        int addFrom (ADIF const& from, QString const& date);
        /* CE3TSK 2026-12-19 (TODO.md 3.-399, the operator): the LoTW confirmations downloaded count as worked where the log
           lacks their QSOs - an installation without the whole log (another computer) knew none of them. addMissing () adds
           here every QSO of `from` that `log` does not hold: the same call, band, mode and day - LoTW's DATA (an FT2 QSO
           comes back so) with any mode; where the log holds the QSO, its record is the one that counts (its square, not the
           partner's LoTW square). A QSO two sources both hold is added once (the same square too). The number added.
           (2026-12-20, TODO.md 3.-403, the review of 65e94b4, the operator's decisions) Only a QSO in a mode this program logs
           (logged_mode ()): LoTW, Club Log and QRZ.com hold every mode, and an SSB or CW QSO made a DXCC "worked on 20 m" on a
           complete log, where rc14 called it. And "holds" means the whole file: a QSO the log's filters leave out ("Use current
           grid", "Use current callsign", the start date) is still held - so the grid filter keeps its meaning where the log
           knows the grid; a QSO the log lacks counts from any grid.
           alsoWorked () names a book whose QSOs answer this one's worked questions too: the match functions alone ask it -
           the QSOs themselves (getData, getCount, newestDate, addFrom, contestQsos) stay this book's. Null: none; never
           this book itself. */
        int addMissing (ADIF const& from, ADIF const& log);
        void alsoWorked (ADIF* also);
        static bool logged_mode (QString const& mode);   // (3.-403) a mode this program logs, as load () reads it back
        int getCount(const QString mode="");

        // open ADIF file and append the QSO details. Return true on success
        bool addQSOToFile(const QString hisCall, const QString hisGrid, const QString mode, const QString rptSent, const QString rptRcvd, QDateTime const& dateTimeOn, QDateTime const& dateTimeOff, const QString band,
                                const QString comments, const QString name, const QString strDialFreq, const QString m_myCall, const QString m_myGrid, const QString m_txPower,const bool send_to_eqsl,
                          /* CE3TSK 2026-11-13 (TODO.md 3.-247): ADIF PROP_MODE, SAT_NAME, SAT_MODE, FREQ_RX, BAND_RX -
                             each written only when it is not empty (satlog.h) */
                          QString const& propMode = QString {}, QString const& satName = QString {},
                          QString const& satMode = QString {}, QString const& freqRx = QString {}, QString const& bandRx = QString {},
                          /* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2c): further fields as they are to stand in the record, each
                             with its space in front - a JTTY QSO's exchange (jttylog.h) */
                          QString const& more = QString {});

        static QString bandFromFrequency(double dialFreq);

    private:
        struct QSO
        {
            QString call,band,mode,date,gridsquare,name;
        };

        QHash<QString, int> _counts;
        QMultiHash<QString, QSO> _data;
        bool _oncePerContest = false;   /* CE3TSK 2026-12-29 (TODO.md 3.-445): see oncePerContest () */
        bool bringsMultipliers (QSO const&) const;   // asked before the QSO is in _data
        QHash<QString, int> _cqzWorked;
        QHash<QString, int> _ituzWorked;
        QHash<QString, int> _countriesWorked;
        QHash<QString, int> _gridsWorked;
        QHash<QString, int> _pxsWorked;
        QHash<QString, int> _callsWorked;
        QHash<QString, int> _cqzbandWorked;
        QHash<QString, int> _ituzbandWorked;
        QHash<QString, int> _countriesbandWorked;
        QHash<QString, int> _gridsbandWorked;
        QHash<QString, int> _pxsbandWorked;
        QHash<QString, int> _callsbandWorked;
        QHash<QString, int> _cqzmodeWorked;
        QHash<QString, int> _ituzmodeWorked;
        QHash<QString, int> _countriesmodeWorked;
        QHash<QString, int> _gridsmodeWorked;
        QHash<QString, int> _pxsmodeWorked;
        QHash<QString, int> _callsmodeWorked;
        QHash<QString, int> _cqzbandmodeWorked;
        QHash<QString, int> _ituzbandmodeWorked;
        QHash<QString, int> _countriesbandmodeWorked;
        QHash<QString, int> _gridsbandmodeWorked;
        QHash<QString, int> _pxsbandmodeWorked;
        QHash<QString, int> _callsbandmodeWorked;
        /* CE3TSK: WW Digi contest - worked 2 character grid fields. Deliberately separate
           from the grid hashes: keying those by 2 characters would let "FF" plus band "20m"
           collide with square "FF20" plus a mode starting with m. */
        QHash<QString, int> _fieldsWorked;
        QHash<QString, int> _fieldsbandWorked;
        QHash<QString, int> _fieldsmodeWorked;
        QHash<QString, int> _fieldsbandmodeWorked;
        QHash<QString, int> _statesWorked;       /* CE3TSK: see matchState () */
        QHash<QString, int> _statesbandWorked;
        QHash<QString, int> _statesmodeWorked;       /* CE3TSK 2026-10-04: per mode, and per band and mode */
        QHash<QString, int> _statesbandmodeWorked;
        void addState (QString const& masterPrefix, QString const& call, QString const& gridsquare, QString const& band, QString const& mode);
        QString _filename;
        CountryDat _countries;
        ADIF* _also = nullptr;   /* CE3TSK 2026-12-19 (TODO.md 3.-399): see alsoWorked () */
        QMultiHash<QString, QString> _outside;   /* (3.-403) the QSOs load () left out by its filters: call|band|date -> mode */

        QString _extractField(const QString line, const QString fieldName);
};


#endif

