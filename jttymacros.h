// -*- Mode: C++ -*-
#ifndef JTTYMACROS_H__
#define JTTYMACROS_H__

/* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2b): JTTY's macros and keys - the side of them that is the main window's
 * thread. DERIVED FROM WSJT-X 3.3.0-beta11's widgets/mainwindow_jtty.cpp (K1JT and the WSJT Development Group,
 * GPL v3): what its window does in sendJttyFunctionKey (), jttyEnterSendsMessage (), jtty_key_struck (),
 * jtty_msg_expand () and refreshJttyMacroControls () is one object here, beside the transmit object
 * (jttytransmit.h) and for the same two reasons: it can be driven without a window (test/harness/test_jttymacros),
 * and the main window, which is gnu++11, need not read WSJT-X's C++17 headers - this header is valid in both.
 * WSJT-X's own files do the work and stand in the trees as they are: the macro sets and their Enter sequences
 * (widgets/JttyMacroSets), the table of which key does what by where the keyboard is (widgets/JttyKeyRouter), the
 * editor (widgets/JttyMacroEditor), the tokens (widgets/JttyMessages.hpp, lib/jtty/JttyTransmit).
 *
 *   the sets        three that are always there - Run, S&P, Chat - and the operator's own; sixteen macros a set, F1
 *                   to F8 and Shift+F1 to Shift+F8, each a label and a text; kept in the settings (WSJT-X's
 *                   MacroLibrary, its keys, in the group the caller has open).
 *   a macro         its text with the tokens put in - %M my call, %H the DX call, %G my grid, %R his report - is
 *                   appended at the END of the Tx box, where the operator sees what will go out. "%[" in it turns
 *                   the transmitter on, "%]" sends everything and turns it off (alone, it keys too: a one-shot
 *                   over that carries the end mark). With neither the text just stands in the box.
 *   the contest side   %E the exchange, %N the serial number, %Q the call that is next, %L "log the QSO": step
 *                   2c's, with the fields they read. Until then a macro that has one is REFUSED with a word
 *                   (setContestSide ()).
 *   typed text      what is typed is expanded when it is committed (the transmit object asks: setExpander).
 *   Enter           with "Enter sends message": in a set that has a QSO's sequence (Run: F1 CQ, F2 call and
 *                   exchange, F3 TU; S&P: F4 my call, F2, F3) Enter sends the sequence's next key - unless
 *                   something is typed, which is what goes out then; in a set that has none (Chat) Enter is
 *                   "send": the box once, or the over's end. Without it Enter is a line's end in the box - and a
 *                   line's end ends a message when the line goes out in one piece with what follows it (WSJT-X's
 *                   packer marks the last frame of a line). A line's end handed over ALONE, at the head of the
 *                   next piece - typed with the transmitter on behind words that have already gone - is lost:
 *                   the far end reads the words on both sides of it run together ("TU 73DE CE3ABC K": shown by
 *                   experiment). WSJT-X's own commit does the same; inherited, and named in the plan's 8g.
 *   the keys        whatever has the keyboard, in the main window and the Wide Graph: F1-F8 and Shift+F1-F8 the
 *                   macros, F10 the DX call's field, Shift+F11 / Shift+F12 the Tx frequency 150 Hz down / up,
 *                   Ctrl+Up / Ctrl+Down an earlier over, Enter as above; and while no field has the keyboard
 *                   what is typed goes to the Tx box's end. This program's own uses of those keys (F1 the web
 *                   site, F2 Settings, F3, F5, F6, F7 ...) stay in its menus and are not the keys' while the mode
 *                   is on (decision 8). F9 and Esc are the main window's own (keyPressEvent ()): not taken here.
 *                   WSJT-X's font zoom (Ctrl+=, Ctrl+-, Ctrl+0) and its "aliases for one beta" are not taken.
 */
#include <functional>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

class JttyTransmit;
class QKeyEvent;
class QPlainTextEdit;
class QSettings;
class QWidget;

class JttyMacros final
  : public QObject
{
  Q_OBJECT

public:
  // what the tokens stand for, as the window has it at the moment it is asked
  struct Context
  {
    QString myCall;
    QString hisCall;
    QString grid;
    QString callNext;     // step 2c
    QString exchange;     // step 2c: the configured exchange of the profile
    int serial;           // step 2c
    int snr;              // his report: of the line that was picked (step 2c), -10 until then
    int profile;          // step 2c: 0 none, 1 Field Day, 2 RTTY Roundup
    Context () : serial {1}, snr {-10}, profile {0} {}
  };

  // tx: the transmit object; box: its Tx box
  JttyMacros (JttyTransmit * tx, QPlainTextEdit * box, QObject * parent = nullptr);
  ~JttyMacros ();

  // as the main window has them
  void setEnabled (bool on);                                    // the mode is JTTY: the keys are taken
  bool enabled () const;
  bool attached () const;                                       // the transmit object is still there (it may go first)
  void setWindows (QWidget * mainWindow, QWidget * wideGraph);  // where a key is ours; nowhere else (a dialog's keys are its own)
  void setQsoFields (QList<QWidget *> const& fields);           // the DX call's field (and step 2c's): Enter there
  void setContext (std::function<Context ()> context);
  void setKey (std::function<void (bool on, bool finalOver)> key);   // the transmitter on or off: the window's own way, with its holds
  void setSend (std::function<void ()> send);                   // "send": the box once, or the over's end - the window's own way
  /* (step 2c, its review; ours) what holds a macro that logs, in the window's word - or nothing. The Log QSO window
     holds ONE QSO: a "%L" while it is still open, unanswered, would put the next QSO in the place of one that is not
     logged yet (WSJT-X queues them). Such a macro is refused with the word, and nothing of it goes into the box. */
  void setLogHold (std::function<QString ()> hold);
  void setContestSide (bool on);                                // step 2c: %E %N %Q %L are served

  // the sets
  void load (QSettings& settings);                              // in the group the caller has open
  void save (QSettings& settings) const;
  static int keyCount ();                                       // 16
  static QStringList builtInSets ();                            // Run, S&P, Chat: the panel's three buttons
  QString currentSet () const;
  bool currentIsBuiltIn () const;
  bool chatStyle () const;                                      // the current set has no QSO sequence
  bool contestStyle () const;                                   // (step 2c) it walks a QSO, or a macro of it names a contest token
  bool select (QString const& name);
  bool edit (QWidget * parent);                                 // WSJT-X's editor; true when its OK was pressed
  static void editorTips (QWidget * editor);                    // ours on that editor: its tips folded, its Enter list's in this program's words
  QString keyName (int key) const;                              // 1..16: "F1" .. "Shift+F8"
  QString buttonText (int key) const;                           // "F1: CQ", "S-F1"
  QString toolTip (int key) const;
  bool hasMacro (int key) const;
  QString macroText (int key) const;

  // the options
  bool enterSends () const;
  void setEnterSends (bool on);
  bool myCallPrefix () const;
  void setMyCallPrefix (bool on);

  // the operator
  Q_SLOT bool functionKey (int key);                            // a macro, by its key or its button; true when it was the macro's to take
  Q_SLOT void enter ();                                         // Enter, when it sends
  Q_SLOT void dxCallChanged ();                                 // another station: the QSO's sequence begins anew
  int enterStep () const;                                       // 0 idle, 1 the call sent, 2 the exchange sent, 3 done
  QString expanded (QString const& text) const;                 // typed text with its tokens put in

  Q_SIGNAL void changed ();                                     // the sets, the current one, an option: the panel
  Q_SIGNAL void status (QString const& word);
  Q_SIGNAL void focusDxCallWanted ();                           // F10
  Q_SIGNAL void txFrequencyStep (int hz);                       // Shift+F11, Shift+F12
  Q_SIGNAL void logWanted ();                                   // %L (step 2c)
  Q_SIGNAL void nextQsoWanted (QString const& call);            // %Q with %L (step 2c): the call that is next becomes the DX call

protected:
  bool eventFilter (QObject * object, QEvent * event) override;

private:
  struct impl;
  impl * m_;
};

#endif
