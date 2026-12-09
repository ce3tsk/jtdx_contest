#ifndef JTTYLOG_H
#define JTTYLOG_H
/* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2c, section 8h): a JTTY contest QSO on its way into the log.

   WSJT-X keeps the exchange that was sent and the one that was received in two fields of its own and writes them
   as ADIF's STX / SRX or STX_STRING / SRX_STRING (logbook/AdifQso.cpp), with "599 " put in front of each when the
   QSO is logged (widgets/mainwindow_jtty.cpp, logJttyQso (): "the log reads the report from the first word").
   This program's Log QSO window has a report sent and a report received and no exchange: in the mode the two
   fields carry both - "599 001" - where the operator sees and can correct them, and at OK the first word is the
   report and what follows it the exchange. The rules, in one place for the window and for both ADIF writers; no
   state, nothing of Qt's widgets: test/harness/test_jttylog.cpp. */
#include <QString>

namespace jtty_log
{
  /* an exchange as the log takes it (WSJT-X's logJttyQso ()): upper case, single spaces, "599 " in front - the
     mode sends no report, the contest's is 599; an empty one stays empty, one that begins with the report stays
     as it is */
  inline QString logged (QString const& text)
  {
    QString const exchange {text.simplified ().toUpper ()};
    if (exchange.isEmpty () || exchange.startsWith (QStringLiteral ("599 "))) return exchange;
    return QStringLiteral ("599 ") + exchange;
  }

  /* the Log QSO window of a JTTY QSO is confirmed while another station stands in DX Call - "TU Now" has put the
     next one there before the window was answered: what logging does to the DX call (cleared, where the operator
     has that on) is not done to the next station's. Any other mode: never. */
  inline bool station_gone (QString const& mode, QString const& loggedCall, QString const& dxCall)
  {
    return mode == QLatin1String ("JTTY") && loggedCall.trimmed ().toUpper () != dxCall.trimmed ().toUpper ();
  }

  // a report field of the Log QSO window in the mode: its first word is the report, the rest the exchange
  struct Field
  {
    QString report;
    QString exchange;
  };

  inline Field field (QString const& text)
  {
    QString const t {text.simplified ()};
    int const space {t.indexOf (QLatin1Char (' '))};
    Field f;
    f.report = space < 0 ? t : t.left (space);
    if (space >= 0) f.exchange = t.mid (space + 1);
    return f;
  }

  // what an ADIF value may hold of it: printable ASCII, and no "<" or ">" (WSJT-X's to_adi_text)
  inline QString adif_text (QString const& value)
  {
    QString out;
    for (QChar const ch : value)
      {
        if (ch == QLatin1Char ('<') || ch == QLatin1Char ('>')) continue;
        out += (ch < QLatin1Char (' ') || ch > QLatin1Char ('~')) ? QChar {QLatin1Char ('?')} : ch;
      }
    return out;
  }

  // a serial number: digits alone, and more than nought (WSJT-X: the word's toUInt ())
  inline bool serial (QString const& exchange)
  {
    if (exchange.isEmpty ()) return false;
    for (QChar const ch : exchange) if (ch < QLatin1Char ('0') || ch > QLatin1Char ('9')) return false;
    return exchange.toUInt () > 0;
  }

  /* ADIF's fields for the two exchanges, each with a space in front, for the end of a record: a serial number as
     STX / SRX - written as it was sent, "001" -, anything else as STX_STRING / SRX_STRING, nothing for an empty
     one. upper: the tags as the record for the UDP clients has them; the log file's are lower case. */
  inline QString adif (QString const& sent, QString const& received, bool upper)
  {
    auto const one = [upper] (QString const& exchange, char const * number, char const * string) -> QString {
      QString const value {adif_text (exchange.simplified ())};
      if (value.isEmpty ()) return QString {};
      QString const tag {QString::fromLatin1 (serial (value) ? number : string)};
      return QStringLiteral (" <") + (upper ? tag.toUpper () : tag.toLower ()) + QLatin1Char (':')
        + QString::number (value.size ()) + QLatin1Char ('>') + value;
    };
    return one (sent, "STX", "STX_STRING") + one (received, "SRX", "SRX_STRING");
  }
}

#endif
