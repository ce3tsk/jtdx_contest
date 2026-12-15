// -*- Mode: C++ -*-
#ifndef Q65PILEUP_H
#define Q65PILEUP_H

/* CE3TSK 2026-12-14 (Q65_PLAN.md 8h; decisions 32 to 36): Q65 Pileup - WSJT-X 3.3.0-beta11's special operating
   activity Q65_PILEUP, here a switch of the Q65 menu (Decode > Q65 decoding > Pileup, [Common] Q65Pileup, off unless
   stored; decision 33). What the main window asks of it, as rules alone, so that they are tested without the window
   (test_q65pileup):

   - when it is in force: the mode is Q65 and the switch is on. Pileup lives in Q65 alone, as WSJT-X's leaves its
     activity with any other mode; here the switch keeps its mark in another mode and is in force again in Q65;
   - the mode label: "Q65-60A Pileup";
   - the FLAG, the spare 78th bit of a Q65 message, which the other station's decoder shows as "#" behind the q mark
     ("I copied your last transmission"). DERIVED FROM WSJT-X 3.3.0-beta11's widgets/mainwindow.cpp,
     m_q65PileupCopiedLastRxCall: a decode whose SENDER - the message's second word, or the third behind "CQ xx" -
     is the base call of the station in the DX Call box marks the flag; whether the message was sent to us is not
     asked (his CQ marks it too); the transmission that follows sends it (genq65's iflag 1) when Pileup is in force
     and the call is still the one in the box - and forgets it, sent or not: one transmission takes it. It is
     forgotten too when a decode of fresh audio begins (not a recording's, not the Decode button's), when the DX
     call changes, and when the mode or the switch changes.
     AND ONE RULE OF THIS PROGRAM'S, decision 37 (2026-12-14, the operator: "yes, build the same message, same flag
     rule"): THE SAME MESSAGE GOES OUT WITH THE SAME FLAG. The flag is part of the coded message: a text sent with
     it and without it are two codewords, and a station that averages our periods adds up two different words - by
     WSJT-X's rule the flag of a message repeated on weak signals changes from period to period (a run of 73s
     goes 1 0 0 0), and WSJT-X's own decoder then reads from the average what it reads from a constant flag only
     1.5 dB stronger (Q65_PLAN.md 8h). So the flag of a message is decided by WSJT-X's rule when its text first
     goes out to the station in the box, and every repeat of that text to that station carries the same flag,
     whatever was decoded since. Another text, another DX call, Pileup out of force, another mode: decided anew.
     A decode of fresh audio forgets the mark and not what was sent (periodBegins ()); a change of the DX call,
     the mode or the switch forgets both (forget ());
   - (P3) the CALLERS WINDOW's rows. The decoder keeps the callers in tsil.3q (lib/q65/decode_q65.f90); WSJT-X's
     get_q3list (lib/q65/get_q3list.f90) reads it for the window - the callers of the last 24 hours with the Moon's
     elevation at each one's grid, those whose Moon is more than 5 degrees down left out (not for a recording, and
     not with this program's switch "Show callers whose Moon is down", decision 35), sorted by frequency - as rows
     of 37 characters: i2,'.',i6,2x,a6,2x,a4,i5,f7.1,1x,a1 - number, frequency, call, grid, elevation, age in hours
     and a last byte nought, where WSJT-X's window puts "#" for a caller whose last line carried the flag. Which
     callers those are is CopiedCallers: each decode in force says of its sender whether it carried "#". */

#include <QSet>
#include <QString>
#include <QStringList>

namespace q65_pileup
{
  inline bool on (bool q65, bool switched_on) {return q65 && switched_on;}

  inline QString label (QString const& q65_label, bool on) {return on ? q65_label + QStringLiteral (" Pileup") : q65_label;}

  class CopiedFlag
  {
  public:
    // a decode in force: sender as the line names him, dx_base_call the DX Call box's base call
    void decoded (QString const& sender, QString const& dx_base_call)
    {
      if (!dx_base_call.isEmpty () && sender == dx_base_call) call_ = dx_base_call;
    }
    // the transmission that is being made, its text as sent: 1 when it carries the flag, 0 when not. A repeat of the
    // text last sent to the same station carries that one's flag (decision 37); else WSJT-X's rule. The mark is
    // gone either way
    int take (bool in_force, QString const& dx_base_call, QString const& message)
    {
      int flag;
      if (in_force && sent_ && message == sentText_ && dx_base_call == sentTo_)
        flag = sentFlag_;
      else
        flag = in_force && !call_.isEmpty () && call_ == dx_base_call ? 1 : 0;
      sent_ = in_force;
      sentText_ = message;
      sentTo_ = dx_base_call;
      sentFlag_ = flag;
      call_.clear ();
      return flag;
    }
    void periodBegins () {call_.clear ();}                                // a decode of fresh audio: the mark alone
    void forget () {call_.clear (); sent_ = false; sentText_.clear (); sentTo_.clear (); sentFlag_ = 0;}
    bool marked () const {return !call_.isEmpty ();}

  private:
    QString call_;
    bool sent_ {false};       // a message went out in force, and these say which, to whom, with which flag
    QString sentText_;
    QString sentTo_;
    int sentFlag_ {0};
  };

  // the callers whose last line carried the flag (WSJT-X's m_q65PileupCopiedCallers)
  class CopiedCallers
  {
  public:
    void decoded (QString const& sender, bool copied)
    {
      if (sender.isEmpty ()) return;
      if (copied) calls_.insert (sender); else calls_.remove (sender);
    }
    bool contains (QString const& call) const {return calls_.contains (call);}
    void forget () {calls_.clear ();}

  private:
    QSet<QString> calls_;
  };

  /* (2026-12-14, the review of 8h, finding 2) the callers' file is the decoder's too: it reads it as a decode begins and writes it
     back as the decode ends - what it read, with the callers it heard. A call taken off the file in between (Ctrl+click, a QSO
     logged) or the list erased was undone by that write (reproduced: test/decode/q65callers_race.sh). Such an edit, made while a
     decode is under way, is made again when that decode has ended: these are what is to be made again */
  class CallersEdits
  {
  public:
    void removed (QString const& call, bool decoding) {if (decoding && !erased_ && !call.isEmpty () && !calls_.contains (call)) calls_ << call;}
    void erased (bool decoding) {if (decoding) {erased_ = true; calls_.clear ();}}
    // the decode has ended: the erase to make again, else the calls to take off again - and nothing waits any more
    bool takeErased () {bool const e {erased_}; erased_ = false; return e;}
    QStringList takeRemoved () {QStringList r; r.swap (calls_); return r;}

  private:
    QStringList calls_;
    bool erased_ {false};
  };

  // whether a decode line's flags (q65mode.h flags ()) end in the flag's "#"
  inline bool copied (QString const& flags) {return flags.startsWith ('q') && flags.endsWith ('#');}

  int constexpr max_callers {50};    // lib/q65/q65_limits.h Q65_CALLER_CAPACITY
  int constexpr row_width {37};      //   Q65_CALLER_ROW_WIDTH
  inline QString row_call (QString const& row) {return row.mid (11, 6).trimmed ();}
  inline QString row_grid (QString const& row) {return row.mid (19, 4).trimmed ();}
  // the row as the window shows it: its 36 characters and "#" or a blank in place of the last byte
  inline QString shown_row (QString const& row, bool copied) {return row.left (row_width - 1).leftJustified (row_width - 1) + (copied ? '#' : ' ');}
  inline QString header () {return QStringLiteral ("  N   Freq  Call    Grid   El   Age(h)");}
}

#endif
