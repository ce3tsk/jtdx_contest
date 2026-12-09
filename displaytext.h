
// -*- Mode: C++ -*-
#ifndef DISPLAYTEXT_H
#define DISPLAYTEXT_H

#include "contestrules.h"
#include <QTextEdit>
#include <QHash>
#include "logbook/logbook.h"
#include "decodedtext.h"
#include "qsohistory.h"
#include "Radio.hpp"
#include "Configuration.hpp"   /* CE3TSK: SpecialOperatingActivity and contest scoring */

class Configuration;

class DisplayText : public QTextEdit
{
    Q_OBJECT;
public:
    explicit DisplayText(QWidget *parent = 0);
    void setConfiguration(Configuration const *);
    void setContest (contest_rules::Rules const& r) { contest_ = r; }   // CE3TSK: what setConfiguration () reads from the settings
    // CE3TSK 2026-10-20: this window shows the distance and azimuth after the country (distancefield.h) - Band Activity
    void setDistanceField (bool on) { distanceField_ = on; }
    // CE3TSK 2026-10-23: Misc > Hide clear phantom messages - such a line is not drawn, all else as shown (Verdict::clearPhantom ())
    void setHideClearPhantoms (bool on) { hideClearPhantoms_ = on; }
    /* CE3TSK 2026-11-21 (TODO.md 3.-280, QSL_CONFIRMATIONS_PLAN.md steps 2 and 3): the confirmations downloaded (Club Log's
       LoTW QSLs, clublog_qsl.adi), judged by the log's own cty.dat. A LoTW user worked but not LoTW-confirmed then counts
       as never worked, in the colour of its own (Configuration::countUnconfirmedAsNew). 2026-11-22 (the operator): taken
       only while they hold a QSO - none downloaded, a download with none, none of My Call's - or every LoTW user worked
       would count as new */
    /* CE3TSK 2026-11-22: the confirmations (none while they hold no QSO) and, beside them, the log's QSOs confirmed for now
       (LogBook::takePending) - the violet tier counts both, the LoTW-confirmed colour the confirmations alone (D12) */
    void setConfirmations (LogBook * confirmed, LogBook * pending = nullptr);
    /* CE3TSK 2026-09-30: where a window line's marker stands - right after the message, where
       displayDecodedText cuts the decoder's line: 49 for FT8, FT4 and FT2 (seconds in the time), 40 for
       JT65 and JT9. The country follows it. */
    static int lineMarkerColumn (QString const& line) {return line.indexOf (' ') > 4 ? 49 : 40;}
    /* CE3TSK 2026-10-01: a word in doubt (phantomdecodes.h) carries this property and its colour as the underline
       colour; the window draws the wave itself (paintEvent), 2 px thick - Qt's own WaveUnderline is one pixel. */
    static constexpr int DoubtProperty = QTextFormat::UserProperty + 0x7d0;
    static bool isDoubt (QTextCharFormat const& f) {return f.property (DoubtProperty).toBool ();}
    /* CE3TSK 2026-10-19: the tooltip of a likely phantom decode's line - why it is one, and what is done with it */
    static QString doubtToolTip (phantom_decodes::Verdict const&, QString const& country, int snr);
    /* CE3TSK 2026-11-22 (TODO.md 3.-280): the tooltip of a line in the colour of a LoTW user worked but not LoTW-confirmed -
       `worked` names what was worked in the tier that fired, as that tier counts it ("Germany (40m FT8)") */
    // (3.-299, LD5) lotw_direct: a LoTW login saved - the last sentence names LoTW's own download, not Club Log's and QRZ.com's steps
    static QString unconfirmedToolTip (QString const& call, QString const& worked, bool lotw_direct = false);
    /* CE3TSK 2026-11-22 (the operator): every decode line's tooltip - the caller and its DXCC in bold, what the line's
       colours say (the tier, then the unconfirmed LoTW user's why, then the rest), what its mark says, then why it is a
       likely phantom decode. The plain sentences are escaped here; `unconfirmed` and `phantom` are paragraphs already */
    static QString lineToolTip (QString const& head, QString const& tier, QString const& unconfirmed, QStringList const& colours,
                                QStringList const& marks, QString const& phantom);
    // the tier that fired (decode_priority level), what it counts and, for an "on band/mode" tier, where: "New DXCC on 20m FT8: Germany"
    static QString tierSentence (int level, QString const& value, QString const& where);
    // what the decoder's mark says, and the LoTW user's
    static QStringList markSentences (QString const& mark, bool lotw, bool windowCopy = false, bool jt = false);
    void setMyContinent (QString const&);
    void setContentFont (QFont const&);
    /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the font the lines are written in - JTTY's lines are written by
       jttylines.h. The font as it was SET: m_charFormat serves every line and is bold behind a line written bold
       (the review of step 1: a JTTY line behind a separator came out bold). */
    QFont contentFont () const { return contentFont_; }
    /* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2c): the last double click - where in the text it fell, and the keys that
       were held. selectCallsign () tells Alt and Ctrl; JTTY's click has a meaning with Shift too, and takes the word
       between spaces at the place clicked - which the selection Qt makes of a double click does not give. */
    int clickPosition () const { return clickPosition_; }
    Qt::KeyboardModifiers clickModifiers () const { return clickModifiers_; }
    void insertLineSpacer(QString const&);
    int displayDecodedText(DecodedText* decodedText, QString myCall, QString hisCall, QString hisGrid,
                           bool once_notified, LogBook logBook, QsoHistory& qsoHistory,
                           QsoHistory& qsoHistory2, double dialFreq = 0, const QString app_mode = "",
                           bool bypassRxfFilters = false, bool bypassAllFilters = false, int rx_frq = 0,
                           QStringList wantedCallList = QStringList(), QStringList wantedPrefixList = QStringList(), QStringList wantedGridList = QStringList(),
                           QStringList wantedCountryList = QStringList(), bool windowPopup = false, QWidget* window = NULL);
    void displayTransmittedText(QString text, QString myCall, QString hisCall, QString skip_tx1, QString modeTx, qint32 txFreq,
                                QColor color_TxMsg, QsoHistory& qsoHistory);
    void displayQSY(QString text);
    void displayContestNotice(QString text);   // CE3TSK: why the software just dropped a QSO
    void displayFoxVerification(QString const& line, int verdict);   // CE3TSK: 1 verified (green), 2 invalid (red), 0 plain (a shown OTP line)
signals:
    void selectCallsign(bool alt, bool ctrl);

public slots:
  /* CE3TSK 2026-09-30: doubtful - (column, length) of the words of `text` in doubt, cntryDoubtFrom -
     where the doubtful part of `cntry` starts (-1: none); both get the red wave underline of a
     likely phantom decode (phantomdecodes.h); 2026-10-19 toolTip - the line's, on every part of it (doubtToolTip);
     2026-11-12 inverted - the line's text and background swapped: a wanted call's colour is then its background */
  void appendText(QString const& text, QString const& bg = "#ffffff", QString const& color = "#000000", int std_type = 0, QString const& servis = " ", QString const& servis_color = "#000000", QString const& cntry = " ", bool forceBold = false, bool strikethrough = false, bool underline = false, bool DXped = false, bool overwrite = false, bool wanted = false, QList<QPair<int, int>> const& doubtful = QList<QPair<int, int>> (), int cntryDoubtFrom = -1, QString const& toolTip = QString (), QString const& field = QString (), int fieldColumns = 0, bool inverted = false,
                  QString const& tier = QString ());   // (3.-301) a violet line's message: its tier's colour

protected:
    void mouseDoubleClickEvent(QMouseEvent *e);
    void paintEvent (QPaintEvent *e) override;   /* CE3TSK: Qt's text, then the waves of the words in doubt */

private:

    bool scroll_;
    bool bold_ = false;   /* CE3TSK 2026-10-18: until setContentFont () - appendText () reads it (TODO.md 3.-133) */
    QFont contentFont_;   /* CE3TSK 2026-12-07: what setContentFont () was given (contentFont ()) */
    int clickPosition_ = -1;                                  /* CE3TSK 2026-12-08: the last double click (clickPosition ()) */
    Qt::KeyboardModifiers clickModifiers_ = Qt::NoModifier;
    contest_rules::Rules contest_; /* CE3TSK: what the contest being run asks (contestrules.h) */
    /* CE3TSK: copied in setConfiguration() like every other setting, rather than keeping a
       Configuration pointer - this class deliberately holds no such pointer. my_grid can
       only change through the settings dialog, which calls setConfiguration() again. */
    QString myGrid_ = "";
    Configuration::SpecialOperatingActivity specialOp_ = Configuration::SpecialOperatingActivity::NONE;
    bool wastx_ = false;   /* CE3TSK 2026-10-18: nothing sent yet - displayTransmittedText () reads it before a decode sets it */
    bool useDarkStyle_;
    bool displayCountryName_;
    bool displayCountryPrefix_;
    bool displayUSStates_ = true;   /* CE3TSK 2026-10-02: "USA, CA" (usstates.h) */
    bool distanceField_ = false;    /* CE3TSK 2026-10-20: this window shows the distance field (distancefield.h) */
    bool showDistance_ = false;     //   its parts, as Settings > General has them, and the unit
    bool showAzimuth_ = false;
    bool miles_ = false;
    bool displayNewCQZ_;
    bool displayNewCQZBand_;
    bool displayNewCQZBandMode_;
    bool displayNewITUZ_;
    bool displayNewITUZBand_;
    bool displayNewITUZBandMode_;
    bool displayNewDXCC_;
    bool displayNewState_;
    bool displayNewDXCCBand_;
    bool displayNewStateBand_;
    bool displayNewStateBandMode_ = false;   /* CE3TSK 2026-10-04 */
    bool callTiers_ = false;    /* CE3TSK 2026-10-03: a new-one tier that judges every decode (zones, DXCC, prefix, call),
                                   and any tier at all (setConfiguration) */
    bool anyTier_ = false;
    /* CE3TSK 2026-10-03 (review item 6): call@band -> the grid that call last sent on the band, from every line - a hidden
       one too, which the history never sees. Only for the grid tier's "could it judge this decode" (displayDecodedText) */
    QHash<QString, QString> gridsHeard_;
    bool displayNewDXCCBandMode_;
    bool displayNewGrid_;
    bool displayNewGridBand_;
    bool displayNewGridBandMode_;
    bool displayNewPx_;
    bool displayNewPxBand_;
    bool displayNewPxBandMode_;
    bool displayNewCall_;
    bool displayNewCallBand_;
    bool displayNewCallBandMode_;
    bool displayPotential_;
    bool displayTxtColor_;
    bool displayWorkedColor_;
    bool displayWorkedStriked_;
    bool displayWorkedUnderlined_;
    bool displayWorkedDontShow_;
    bool beepOnNewCQZ_;
    bool beepOnNewITUZ_;
    bool beepOnNewDXCC_;
    bool beepOnNewState_;
    bool beepOnNewGrid_;
    bool beepOnNewPx_;
    bool beepOnNewCall_;
    bool beepOnMyCall_;
    bool RR73Marker_;
    bool otherMessagesMarker_;
    bool enableCountryFilter_;
    bool enableCallsignFilter_;
    bool enableMyConinentFilter_;
    bool hidefree_;
    bool showcq_;
    bool showcqrrr73_;
    bool showcq73_;
    bool redMarker_;
    bool blueMarker_;
    bool hidehintMarker_;
    bool hide_TX_messages_;
    bool hideClearPhantoms_ {false};   // CE3TSK 2026-10-23: Misc > Hide clear phantom messages
    QsoHistory::Status mystatus_ = QsoHistory::NONE;
    unsigned max_r_time = 0;
    QTextCharFormat m_charFormat;
    QTextCharFormat doubtFormat (QTextCharFormat f) const;   /* CE3TSK: f marked in doubt, for the red wave */
    unsigned last_tx = 0;
    QString mygrid_ = "";
    QString myhisCall_ = "";
    QString myCall_ = "";
    QString myContinent_ = "";
    QString color_MyCall_;
    QString color_CQ_;
    QString color_StandardCall_;
    QString color_WorkedCall_;
    QString color_NewCQZ_;
    QString color_NewCQZBand_;
    QString color_NewITUZ_;
    QString color_NewITUZBand_;
    QString color_NewDXCC_;
    QString color_NewState_;
    QString color_NewDXCCBand_;
    QString color_NewStateBand_;
    QString color_NewGrid_;
    QString color_NewGridBand_;
    QString color_NewPx_;
    QString color_NewPxBand_;
    QString color_NewCall_;
    QString color_NewCallBand_;
    QString color_Unconfirmed_;            // CE3TSK 2026-11-21 (3.-280): a LoTW user worked but not LoTW-confirmed
    bool countUnconfirmed_ = false;        //   ... counted as never worked (Settings > Notifications, on by default)
    QString color_Confirmed_;              // CE3TSK 2026-11-22 (3.-280, D12): a worked call LoTW-confirmed in every tier on
    LogBook * pending_ {nullptr};          // CE3TSK 2026-11-22 (D10, D12): the log's QSOs confirmed for now (setConfirmations)
    bool highlightConfirmed_ = false;      //   ... in its colour (Settings > Notifications, off by default)
    bool lotwDirect_ = false;              //   (3.-299) a LoTW login saved: the tooltip names LoTW's own download
    LogBook * confirmed_ = nullptr;        //   ... by these confirmations (setConfirmations)
    QString hideContinents_;
    QString countries_;
    QString callsigns_;
    
    
};

#endif // DISPLAYTEXT_H
