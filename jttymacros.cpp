// CE3TSK 2026-12-08 (JTTY_PLAN.md step 2b): JTTY's macros and keys - jttymacros.h has the story.
// DERIVED FROM WSJT-X 3.3.0-beta11's widgets/mainwindow_jtty.cpp (K1JT and the WSJT Development Group, GPL v3).
// The functions that are WSJT-X's window's own keep its comments, and each names the function it is.
#include "jttymacros.h"

#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPointer>
#include <QSettings>
#include <QWidget>

#include "jttytransmit.h"
#include "tooltip_wrap.hpp"
#include "widgets/JttyKeyRouter.hpp"
#include "widgets/JttyMacroEditor.hpp"
#include "widgets/JttyMacroSets.hpp"
#include "widgets/JttyMessages.hpp"

struct JttyMacros::impl
{
  impl (JttyMacros * owner, JttyTransmit * t, QPlainTextEdit * b)
    : self {owner}, tx {t}, box {b}
  {
  }

  JttyMacros * self;
  /* (the review of step 2b) guarded: both objects are the main window's children, and Qt deletes children in the
     order they were made - the transmit object first. This object's destructor wrote into it (memory given back:
     found by reading, shown by valgrind). The pointer knows when the object is gone. */
  QPointer<JttyTransmit> tx;
  QPlainTextEdit * box;
  QWidget * mainWindow {nullptr};
  QWidget * wideGraph {nullptr};
  QList<QWidget *> qsoFields;
  std::function<Context ()> context;
  std::function<void (bool, bool)> key;
  std::function<void ()> send;
  std::function<QString ()> logHold;

  Jtty::MacroLibrary library;                               // WSJT-X's m_jttyMacros
  Jtty::EnterStep step {Jtty::EnterStep::Idle};             // m_jttyEnterStep
  bool enabled {false}, contestSide {false};
  bool enterSends {true}, myCallPrefix {true};              // WSJT-X's defaults for its two boxes

  Context now () const { return context ? context () : Context {}; }
  bool mainWindowsKey (QKeyEvent const& e) const;
  QString expand (QString const& text, Context const& c, int serial) const;
  Jtty::KeyFocus focusOf (QWidget const * focus) const;
  bool route (QKeyEvent const& e, QWidget * target, bool act);
};

// jtty_msg_expand (): the tokens of a text put in, from what the window has now
QString JttyMacros::impl::expand (QString const& text, Context const& c, int serial) const
{
  auto const profile = 1 == c.profile ? Jtty::NativeExchangeProfile::FieldDay
    : 2 == c.profile ? Jtty::NativeExchangeProfile::RttyRoundup : Jtty::NativeExchangeProfile::None;
  auto const context = Jtty::nativeMacroContext (c.myCall, c.hisCall, serial, c.grid, c.snr, profile, c.exchange);
  return Jtty::expandLiteralMacro (text, context);
}

// where the keyboard is, as WSJT-X's router asks it (classifyKeyFocus (), which takes its QSO fields as a list
// written out; here they are the window's to name)
Jtty::KeyFocus JttyMacros::impl::focusOf (QWidget const * focus) const
{
  if (!focus) return Jtty::KeyFocus::Other;
  if (focus == box) return Jtty::KeyFocus::TxBox;
  for (auto const * field : qsoFields) {
    if (focus == field) return Jtty::KeyFocus::QsoField;
  }
  return Jtty::classifyKeyFocus (focus, box);
}

// F9 or Esc: the two keys of the mode that are the main window's own (WSJT-X's table: TogglePtt, Abort)
bool JttyMacros::impl::mainWindowsKey (QKeyEvent const& e) const
{
  auto const action = Jtty::routeKey (e.key (), e.modifiers (), e.text (), Jtty::KeyFocus::Other, false).action;
  return Jtty::KeyRoute::Action::TogglePtt == action || Jtty::KeyRoute::Action::Abort == action;
}

JttyMacros::JttyMacros (JttyTransmit * tx, QPlainTextEdit * box, QObject * parent)
  : QObject {parent}
  , m_ {new impl {this, tx, box}}
{
  if (tx) {
    // what is typed is expanded when it is committed; and the Chat style's prefix is asked for then
    tx->setExpander ([this] (QString const& text) { return expanded (text); });
    tx->setOverPrefix ([this] {
        return m_->myCallPrefix && chatStyle () ? m_->now ().myCall : QString {};
      });
  }
}

JttyMacros::~JttyMacros ()
{
  if (m_->tx) {
    m_->tx->setExpander ({});
    m_->tx->setOverPrefix ({});
  }
  delete m_;
}

void JttyMacros::setEnabled (bool on) { m_->enabled = on; }
bool JttyMacros::enabled () const { return m_->enabled; }
bool JttyMacros::attached () const { return nullptr != m_->tx; }
void JttyMacros::setQsoFields (QList<QWidget *> const& fields) { m_->qsoFields = fields; }
void JttyMacros::setContext (std::function<Context ()> context) { m_->context = std::move (context); }
void JttyMacros::setKey (std::function<void (bool, bool)> key) { m_->key = std::move (key); }
void JttyMacros::setSend (std::function<void ()> send) { m_->send = std::move (send); }
void JttyMacros::setLogHold (std::function<QString ()> hold) { m_->logHold = std::move (hold); }
void JttyMacros::setContestSide (bool on) { m_->contestSide = on; }

// the keys are taken before the widget that has the keyboard sees them: one filter for the whole program, which
// passes everything on that is not a key of the main window's or the Wide Graph's while the mode is on
void JttyMacros::setWindows (QWidget * mainWindow, QWidget * wideGraph)
{
  m_->mainWindow = mainWindow;
  m_->wideGraph = wideGraph;
  if (qApp) {
    qApp->removeEventFilter (this);
    if (mainWindow) qApp->installEventFilter (this);
  }
}

void JttyMacros::load (QSettings& settings)
{
  /* (the review of step 2b) WSJT-X's reader walks as many sets as the file's count says, each with its thirty-five
     values: a count that no program wrote - a file mended by hand - holds the start up for minutes. Such a file's
     sets are not read; the sets that are always there stand, and the next save puts the file right. */
  int const count {settings.value (QStringLiteral ("JttyMacroSets/Sets/size"), 0).toInt ()};
  if (count < 0 || count > 1000) m_->library = Jtty::MacroLibrary {};
  else m_->library.load (settings);
  m_->step = Jtty::EnterStep::Idle;
  Q_EMIT changed ();
}

void JttyMacros::save (QSettings& settings) const { m_->library.save (settings); }
int JttyMacros::keyCount () { return Jtty::macroKeyCount; }

QStringList JttyMacros::builtInSets ()
{
  QStringList names;
  for (auto const& set : Jtty::defaultMacroSets ()) names << set.name;
  return names;
}

QString JttyMacros::currentSet () const { return m_->library.current ().name; }
bool JttyMacros::currentIsBuiltIn () const { return m_->library.current ().isBuiltIn (); }
bool JttyMacros::chatStyle () const { return Jtty::EnterRole::Off == m_->library.current ().enterRole; }

/* (step 2c; ours) the set in use is a contest's - the window shows the contest side's fields for it. WSJT-X shows
   Call, Sent and Rcvd for the sets whose Enter walks a QSO (Run, S&P) and the call that is next and the serial
   number always; here one row holds them all, and a set of the operator's own whose macros name the exchange,
   the serial number, the call that is next or the log needs it as much. */
bool JttyMacros::contestStyle () const
{
  if (!chatStyle ()) return true;
  for (int key = 1; key <= Jtty::macroKeyCount; ++key) {
    auto const control = Jtty::parseMacroControl (m_->library.macro (key).text);
    if (control.logQso || control.text.contains (QStringLiteral ("%E")) || control.text.contains (QStringLiteral ("%N"))
        || control.text.contains (QStringLiteral ("%Q"))) return true;
  }
  return false;
}

bool JttyMacros::select (QString const& name)
{
  if (!m_->library.selectByName (name)) return false;
  // (Enter's sequence stays where it is, as in WSJT-X: a click on the style in use in the middle of a QSO is no new QSO)
  Q_EMIT changed ();
  return true;
}

// on_pbEditJttyMacros_clicked (): the editor works on a copy, and the copy is taken when its OK is pressed
bool JttyMacros::edit (QWidget * parent)
{
  JttyMacroEditor editor {m_->library, parent};
  editorTips (&editor);
  if (QDialog::Accepted != editor.exec ()) return false;
  m_->library = editor.library ();
  Q_EMIT changed ();
  return true;
}

/* (the review of 2026-12-10) WSJT-X's editor is kept byte for byte (test/jtty_verbatim.sh), so what is ours about its
   window is done here, before it is shown. Its list "Enter sends:" - the one list of the window with a tip - says
   Enter can "act like the Send message button": a button of WSJT-X's panel, which this program does not have. The
   tip says what the list's third entry does instead. And the window's tips are folded, as every other tip of the
   program is: Qt draws a plain tip in one line however long it is (tooltip_wrap.hpp). */
void JttyMacros::editorTips (QWidget * editor)
{
  for (auto * const list : editor->findChildren<QComboBox *> ())
    if (!list->toolTip ().isEmpty ())
      list->setToolTip (tr ("With Enter sends message checked, what Enter does while this set is in use: "
                            "step through a contest QSO or, with Send message, send the Tx box."));
  wrap_tooltips (editor);
}

QString JttyMacros::keyName (int key) const { return Jtty::macroKeyName (key); }
bool JttyMacros::hasMacro (int key) const { return !macroText (key).isEmpty (); }

QString JttyMacros::macroText (int key) const
{
  return key < 1 || key > Jtty::macroKeyCount ? QString {} : m_->library.macro (key).text;
}

// refreshJttyMacroControls (), a button's two texts
QString JttyMacros::buttonText (int key) const
{
  if (key < 1 || key > Jtty::macroKeyCount) return QString {};
  auto const macro = m_->library.macro (key);
  QString const shortName = key <= 8 ? Jtty::macroKeyName (key) : QStringLiteral ("S-F%1").arg (key - 8);
  return macro.label.isEmpty () ? shortName : QStringLiteral ("%1: %2").arg (shortName, macro.label);
}

QString JttyMacros::toolTip (int key) const
{
  if (key < 1 || key > Jtty::macroKeyCount) return QString {};
  auto const macro = m_->library.macro (key);
  QString const name = Jtty::macroKeyName (key);
  return macro.text.isEmpty () ? tr ("%1: empty").arg (name) : QStringLiteral ("%1: %2").arg (name, macro.text);
}

bool JttyMacros::enterSends () const { return m_->enterSends; }
bool JttyMacros::myCallPrefix () const { return m_->myCallPrefix; }

void JttyMacros::setEnterSends (bool on)
{
  if (on == m_->enterSends) return;
  m_->enterSends = on;
  Q_EMIT changed ();
}

void JttyMacros::setMyCallPrefix (bool on)
{
  if (on == m_->myCallPrefix) return;
  m_->myCallPrefix = on;
  Q_EMIT changed ();
}

int JttyMacros::enterStep () const { return int (m_->step); }

// another station in the DX call: the QSO's sequence begins anew (WSJT-X's on_dxCallEntry_textChanged ())
void JttyMacros::dxCallChanged ()
{
  m_->step = Jtty::EnterStep::Idle;
}

QString JttyMacros::expanded (QString const& text) const
{
  auto const c = m_->now ();
  if (m_->contestSide) return m_->expand (text, c, c.serial);
  /* (the review of step 2b; ours, until step 2c) the contest side's tokens are not served in typed text either:
     "%N" put a serial number on the air that nobody counts, "%E" an exchange of no contest, "%Q" a call from a
     field this version does not have - "50%NEW" went out as "50001EW". They stand as they were typed: kept out of
     WSJT-X's expander behind a character nobody types, and put back. */
  QChar const mark {0xE000};
  QString masked {text};
  for (auto const letter : {'E', 'N', 'Q'})
    masked.replace (QStringLiteral ("%") + QLatin1Char (letter), QString {mark} + QLatin1Char (letter));
  return m_->expand (masked, c, c.serial).replace (mark, QLatin1Char ('%'));
}

// sendJttyFunctionKey ()
bool JttyMacros::functionKey (int index)
{
  if (!m_->enabled || !m_->tx || !m_->box) return false;
  if (index < 1 || index > Jtty::macroKeyCount) return false;
  auto const control = Jtty::parseMacroControl (m_->library.macro (index).text);
  if (control.text.isEmpty () && !control.pttOn && !control.pttOff) return false;
  /* (ours, until step 2c) the contest side's tokens read fields that an object without its contest side has not -
     the exchange and the serial number, the call that is next, the log: a macro that has one is refused with a
     word, and nothing of it is put in the box. (The review of 2026-12-10) The word is no tr () any more: the window
     switches the contest side on once and for all, so no operator reads it - it is the unit test's - and it had
     gone into twenty languages saying of a version that has these fields that it has them not. */
  if (!m_->contestSide
      && (control.logQso || control.text.contains (QStringLiteral ("%E")) || control.text.contains (QStringLiteral ("%N"))
          || control.text.contains (QStringLiteral ("%Q")))) {
    Q_EMIT status (QStringLiteral ("This macro uses the contest fields (%E, %N, %Q or %L), and the contest side is off."));
    return true;
  }
  auto const c = m_->now ();
  if ((control.text.contains (QStringLiteral ("%H"), Qt::CaseInsensitive) || control.logQso)
      && c.hisCall.trimmed ().isEmpty ()) {
    Q_EMIT status (tr ("Enter a DX Call before sending this macro."));
    return true;
  }
  QString const nextCall = c.callNext.trimmed ().toUpper ();
  if (control.text.contains (QStringLiteral ("%Q")) && nextCall.isEmpty ()) {
    Q_EMIT status (tr ("Enter a Call next before sending this macro."));
    return true;
  }
  // (step 2c, its review; ours) a macro that logs waits for the Log QSO window of the QSO before: jttymacros.h
  if (control.logQso && m_->logHold) {
    QString const word {m_->logHold ()};
    if (!word.isEmpty ()) {
      Q_EMIT status (word);
      return true;
    }
  }
  bool const startsNextQso = control.startsNextQso ();

  // Expanded now, so the operator sees exactly what will go out. The trailing
  // space completes the last word, so the whole macro commits in one piece:
  // split word by word it can cost up to 2.5 times as many frames.
  QString macro = control.text;
  macro.replace (QStringLiteral ("%Q"), nextCall);
  QString const text = m_->expand (macro, c, c.serial + (startsNextQso ? 1 : 0));
  if (!text.isEmpty ()) {
    QString const box = m_->box->toPlainText ();
    bool const needsSeparator = !box.isEmpty () && !box.at (box.size () - 1).isSpace ();
    m_->tx->append ((needsSeparator ? QStringLiteral (" ") : QString {}) + text + QStringLiteral (" "));
  }
  if (control.pttOn || control.pttOff) {
    // A macro that ends the over has to key it too: pressed from receive, %]
    // alone would otherwise queue text that nothing ever sends. The keying
    // commit is final whenever the macro closes the over, so it carries EOM.
    if (m_->key) m_->key (true, control.pttOff);
    // The transmitter was not turned on (Tune, the radio's antenna tuner at work: the window's holds), so nothing
    // went out: no step, no log.
    if (!m_->tx->armed ()) return true;
    if (control.pttOff && m_->key) m_->key (false, false);
  }
  m_->step = Jtty::stepAfterKey (m_->library.current ().enterRole, index, m_->step);
  // Last: the Log QSO dialog may take focus, and logging may clear DX Call.
  if (control.logQso) Q_EMIT logWanted ();
  if (startsNextQso) {
    // Logged after its data was captured, so the old QSO keeps its call.
    Q_EMIT nextQsoWanted (nextCall);
    if (control.text.contains (QStringLiteral ("%E"))) m_->step = Jtty::EnterStep::ExchangeSent;
  }
  return true;
}

// jttyEnterSendsMessage ()
void JttyMacros::enter ()
{
  if (!m_->enabled || !m_->tx || !m_->box) return;
  auto const role = m_->library.current ().enterRole;
  // Text the operator typed is what Enter sends, in every set. Appending the
  // sequence's next macro to it put words on the air nobody asked for, and a
  // TU macro's %L logged the QSO as a side effect of sending a sentence.
  bool const typed = !m_->tx->uncommittedText ().trimmed ().isEmpty ();
  if (role == Jtty::EnterRole::Off || typed) {
    if (m_->send) m_->send ();   // as Send message: send the box, or end the over
    return;
  }
  bool const haveDxCall = !m_->now ().hisCall.trimmed ().isEmpty ();
  int const key = Jtty::enterSendsKey (role, m_->step, haveDxCall);
  if (!key) {
    Q_EMIT status (haveDxCall ? tr ("QSO already logged. Enter a new DX Call.")
                              : tr ("Enter a DX Call first."));
    return;
  }
  // After Enter in a QSO field, typing should go to the Tx box again.
  auto * const focus = QApplication::focusWidget ();
  if (focus && m_->qsoFields.contains (focus)) m_->box->setFocus ();
  functionKey (key);
}

/* jtty_key_struck (): called for every key press in the main window and the Wide Graph, before the focused widget
   sees it; true when the key has been consumed. With act false nothing is done: the answer is whether the key
   would be taken - asked when Qt offers the key to its shortcuts first (this program's own F1, F2, F3 ... are menu
   shortcuts). F9 and Esc are not taken here: they are the main window's own keys (keyPressEvent ()), in JTTY as
   in every mode. The font's zoom is not taken at all. */
bool JttyMacros::impl::route (QKeyEvent const& e, QWidget * target, bool act)
{
  auto * const focusWidget = QApplication::focusWidget ();
  /* (ours) the menu bar with the keyboard - Alt pressed and let go, then a letter: the letter opens a menu, and
     Enter and the arrows walk it. None of them is text for the Tx box. */
  if (qobject_cast<QMenuBar const *> (focusWidget ? focusWidget : target)) return false;
  auto const focus = focusOf (focusWidget ? focusWidget : target);
  // A set without a QSO sequence (Chat) sends the Tx box, so Enter in DX Call
  // keeps its usual meaning there.
  bool const enterSendsNow = enterSends
    && (library.current ().enterRole != Jtty::EnterRole::Off || focus != Jtty::KeyFocus::QsoField);
  auto const route = Jtty::routeKey (e.key (), e.modifiers (), e.text (), focus, enterSendsNow);
  using Action = Jtty::KeyRoute::Action;
  bool const repeat = e.isAutoRepeat ();
  switch (route.action) {
  case Action::None:
  case Action::Abort:
  case Action::TogglePtt:
  case Action::ZoomFont:
    return false;
  case Action::AppendToTxBox:
    if (act) tx->append (route.text);
    return true;
  case Action::BackspaceTxBox:
    if (act) tx->backspace ();
    return true;
  case Action::FocusDxCall:
    if (act && !repeat) Q_EMIT self->focusDxCallWanted ();
    return true;
  case Action::FunctionKey:
    if (act && !repeat) self->functionKey (route.functionKey);
    return true;
  case Action::StepTxFrequency:
    if (act) Q_EMIT self->txFrequencyStep (route.txStepHz);
    return true;
  case Action::EnterSendsMessage:
    if (act && !repeat) self->enter ();
    return true;
  case Action::RecallHistory:
    if (act) tx->recall (route.recallStep);
    return true;
  }
  return false;
}

bool JttyMacros::eventFilter (QObject * object, QEvent * event)
{
  if (!m_->enabled || !m_->tx || !m_->box) return false;
  auto const type = event->type ();
  if (QEvent::KeyPress != type && QEvent::ShortcutOverride != type) return false;
  // Child dialogs (Log QSO, message boxes) pass through this filter too. Judge by the receiver: focus and active
  // window can both be null. (A key comes to its window first, which is no widget: passed on.)
  auto * const target = qobject_cast<QWidget *> (object);
  auto * const window = target ? target->window () : nullptr;
  if (!window || (window != m_->mainWindow && window != m_->wideGraph)) return false;
  auto * const key = static_cast<QKeyEvent *> (event);
  /* (the review of step 2b) F9 and Esc are the main window's own keys (keyPressEvent ()) - and the Wide Graph, a
     window of its own, has no F9, and an Esc that halts without cancelling what is typed. Its macros and its
     typing are the mode's since this step: the operator who clicked the waterfall and typed on could not end his
     over there. So those two, pressed in the Wide Graph, are handed to the main window. (WSJT-X's forwarder does
     the same.) */
  if (QEvent::KeyPress == type && window == m_->wideGraph && m_->mainWindow && m_->mainWindowsKey (*key)) {
    QCoreApplication::sendEvent (m_->mainWindow, event);
    event->accept ();
    return true;
  }
  if (QEvent::ShortcutOverride == type) {
    // offered to the shortcuts first: a key of ours is taken out of their hands, and comes back as a key press
    if (!m_->route (*key, target, false)) return false;
    event->accept ();
    return true;
  }
  if (!m_->route (*key, target, true)) return false;
  /* taken - and ACCEPTED: Qt offers a key press that comes back un-accepted to the parent widget next, and this
     filter, which is the application's, would see it there again and take it a second time */
  event->accept ();
  return true;
}
