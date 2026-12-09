// CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY's lines in the two windows - jttylines.h has the story.
// DERIVED FROM WSJT-X 3.3.0-beta11's JttyReceiveResultController.cpp. Built as gnu++17 (the library wsjt_jtty):
// it reads WSJT-X's JttyReceiveLine.hpp and widgets/JttyMessages.hpp.
#include "jttylines.h"

#include <QHash>
#include <QPointer>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTextDocument>
#include <QTextEdit>

#include "JttyReceiveLine.hpp"
#include "widgets/JttyMessages.hpp"

struct JttyLines::impl
{
  struct Line
  {
    QString text;                       // the message as the receiver last said it
    JttyReceiveLine allLine, qsoLine;
    QDateTime began;
    bool admitted {false};              // shown in the Rx Frequency window
  };
  QPointer<QTextEdit> all, qso;
  QFont font;
  bool lowerCase {false};
  bool spotting {false};
  float center {1500.0f};
  float tolerance {20.0f};
  QHash<qint64, Line> liveLines, fileLines;

  // WSJT-X's renderLine (): the line written or rewritten, and the window brought to it
  static void render (QTextEdit * window, JttyReceiveLine& line, JttyReceiveLine::Presentation const& presentation,
                      JttyReceiveLine::Options const& options, QFont const& font, bool chronological)
  {
    if (!window) return;
    auto cursor = line.render (*window->document (), presentation, options, font, chronological);
    if (cursor.isNull ()) return;
    window->setTextCursor (cursor);
    window->ensureCursorVisible ();
  }
};

JttyLines::JttyLines (QTextEdit * all, QTextEdit * qso, QObject * parent)
  : QObject {parent}
  , m_ {new impl}
{
  m_->all = all;
  m_->qso = qso;
}

JttyLines::~JttyLines ()
{
  delete m_;
}

void JttyLines::setFont (QFont const& font) {m_->font = font;}
void JttyLines::setLowerCase (bool on) {m_->lowerCase = on;}
void JttyLines::setSelection (float centerHz, float toleranceHz) {m_->center = centerHz; m_->tolerance = toleranceHz;}
void JttyLines::setSpotting (bool on) {m_->spotting = on;}
void JttyLines::forgetFile () {m_->fileLines.clear ();}

void JttyLines::refresh ()
{
  JttyReceiveLine::Options const options {m_->lowerCase};
  for (auto * window : {m_->all.data (), m_->qso.data ()})
    if (window) JttyReceiveLine::refresh (*window->document (), options, m_->font);
}

// WSJT-X's Radio::is_standard_callsign ()
bool JttyLines::standardCall (QString const& w)
{
  static QRegularExpression const re {
    R"(^\s*([A-Z]{0,2}|[A-Z][0-9]|[0-9][A-Z])([0-9][A-Z]{0,3})(/R|/P)?\s*$)", QRegularExpression::CaseInsensitiveOption};
  return re.match (w).hasMatch ();
}

// WSJT-X's Radio::decoded_grid_pattern ()
bool JttyLines::decodedGrid (QString const& w)
{
  static QRegularExpression const re {R"(\A(?![Rr]{2}73)[A-Ra-r]{2}[0-9]{2}([A-Xa-x]{2}){0,1}\z)"};
  return re.match (w).hasMatch ();
}

bool JttyLines::spottableCall (QString const& w)
{
  static QRegularExpression const re {
    R"(^\s*([A-Z]{1,2}|[A-Z][0-9]|[0-9][A-Z])([0-9][A-Z]{1,3})(/R|/P)?\s*$)", QRegularExpression::CaseInsensitiveOption};
  return re.match (w).hasMatch ();
}

bool JttyLines::isLine (QTextBlock const& block)
{
  return block.isValid () && block.userData () != nullptr;
}

namespace
{
  /* a message's first line as WSJT-X writes it (JttyReceiveLine::formatted ()): the time where there is one, the
     frequency, the SNR in its three places - or three blanks on a line of ours - and two spaces; what follows is
     the message (a line may end behind the frequency). The lines a long message is folded into begin with two
     spaces. */
  QRegularExpression const& lineHead ()
  {
    static QRegularExpression const re {R"(\A(?:\d{6} )? *\d+(?: (?:( {2}\d| -\d| \d{2}|-\d{2,}|\d{3,})|   )  |\z))"};
    return re;
  }
}

/* DERIVED FROM WSJT-X's DisplayText::captureClick () (widgets/displaytext.cpp) and MainWindow::handleDecodeSelection ()
   (trimJttyChatPunctuation ()). */
QString JttyLines::wordAt (QTextBlock const& block, int position)
{
  if (!isLine (block)) return QString {};
  QString const line {block.text ()};
  if (position < 0 || position > line.size ()) return QString {};
  int start {position};
  int end {position};
  while (start > 0 && !line.at (start - 1).isSpace ()) --start;
  while (end < line.size () && !line.at (end).isSpace ()) ++end;
  /* a line that begins with two spaces is one a long message was folded into (wrapMessage ()): all of it is the
     message. (the step's review) One space is the frequency's own, under 1000 Hz on a line with no time in front -
     a recording whose name gives none. */
  auto const head = line.startsWith (QLatin1String ("  ")) ? QRegularExpressionMatch {} : lineHead ().match (line);
  if (head.hasMatch () && start < head.capturedEnd (0)) return QString {};
  return Jtty::trimJttyChatPunctuation (line.mid (start, end - start));
}

int JttyLines::snrOf (QTextBlock const& block)
{
  if (!isLine (block)) return -10;
  auto first = block;
  while (first.text ().startsWith (QLatin1String ("  ")) && isLine (first.previous ())) first = first.previous ();
  auto const head = lineHead ().match (first.text ());
  bool ok {false};
  int const snr {head.hasMatch () ? head.captured (1).trimmed ().toInt (&ok) : 0};
  return ok ? snr : -10;
}

QString JttyLines::plainTextWithout (QTextDocument const& document)
{
  QString text;
  bool first {true};
  for (auto block = document.begin (); block.isValid (); block = block.next ())
    {
      if (isLine (block)) continue;
      if (!first) text += QChar {'\n'};
      first = false;
      QString t {block.text ()};
      for (auto& c : t)   // what QTextDocument::toPlainText () itself replaces
        {
          switch (c.unicode ())
            {
            case 0xfdd0: case 0xfdd1: case QChar::ParagraphSeparator: case QChar::LineSeparator: c = QChar {'\n'}; break;
            case QChar::Nbsp: c = QChar {' '}; break;
            default: break;
            }
        }
      text += t;
    }
  return text;
}

void JttyLines::apply (JttyUpdates const& said, JttyReception const& reception)
{
  auto& lines = said.file ? m_->fileLines : m_->liveLines;
  JttyReceiveLine::Options const options {m_->lowerCase};
  for (auto const& update : said.updates)
    {
      if (update.text.isEmpty ()) continue;
      bool const known {lines.contains (update.messageId)};
      auto& line = lines[update.messageId];
      QDateTime const began {reception.anchor.addMSecs (qRound64 (update.startSeconds * 1000.0))};
      if (!known) line.began = began;
      /* the filler blocks an operator's pause is bridged with travel inside the growing message, between the
         words around them: taken out for the eye, and a message of nothing else is not shown */
      QString const shown {Jtty::stripJttyFillerText (update.text)};
      if (!shown.isEmpty ())
        {
          JttyReceiveLine::Presentation const presentation {reception.group, update.messageId, began,
              update.startSeconds, qRound (update.frequency), shown, update.snr};
          impl::render (m_->all, line.allLine, presentation, options, m_->font, true);
          float const center {reception.current ? m_->center : reception.center};
          float const tolerance {reception.current ? m_->tolerance : reception.tolerance};
          line.admitted = Jtty::shouldApplyToQsoHistory (line.admitted, update.frequency, center, tolerance);
          if (line.admitted) impl::render (m_->qso, line.qsoLine, presentation, options, m_->font, false);
        }
      line.text = update.text;
      if (!shown.isEmpty () && update.terminal != 0)
        {
          Q_EMIT ended (Jtty::formatJttyDecodeLine (qRound (update.frequency), update.snr, shown), line.began,
                        reception.dialHz, said.file, update.terminal);
          if (!said.file && update.terminal == 1 && m_->spotting)
            {
              auto const fields = shown.simplified ().split (QChar {' '}, Qt::SkipEmptyParts);
              if (fields.size () >= 2)
                {
                  auto const& first = fields.at (0);
                  auto const& sender = fields.at (1);
                  bool const structured {(first.compare (QStringLiteral ("CQ"), Qt::CaseInsensitive) == 0
                                          || first.compare (QStringLiteral ("DE"), Qt::CaseInsensitive) == 0
                                          || standardCall (first))
                                         && standardCall (sender) && spottableCall (sender)};
                  bool const own {sender.compare (reception.myCall, Qt::CaseInsensitive) == 0};
                  if (structured && !own && line.began.isValid ())
                    {
                      QString grid;
                      if (fields.size () >= 3 && decodedGrid (fields.at (2))) grid = fields.at (2);
                      Q_EMIT spot (sender, grid, reception.dialHz + qRound (update.frequency), update.snr, line.began.toUTC ());
                    }
                }
            }
        }
      if (update.terminal != 0) lines.remove (update.messageId);
    }
}
