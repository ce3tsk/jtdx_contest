/*
 * maintains QSO Histories and autoselect
 * Created by Arvo ES1JA
 */

#include "qsohistory.h"
#include "priorities.h"   /* CE3TSK 2026-10-03: the named levels and the rules read from them */
#include "modetiming.h"   /* CE3TSK 2026-11-18: messages_77bit () */
void QsoHistory::init()
{
    _data.clear();
    _blackdata.clear();
    _calldata.clear();
    _working = true;
    _CQ.call = "";    
    _CQ.status = NONE;
    _CQ.srx_c = NONE;
    _CQ.srx_p = NONE;
    _CQ.stx_c = NONE;
    _CQ.stx_p = NONE;
    _CQ.count = 0;
    _CQ.b_time = 0;
    _CQ.time = 0;
    _CQ.rx = 0;
    _CQ.distance = 0;
    _CQ.mode = "";
}

QsoHistory::latlng QsoHistory::fromQth(QString const& qth) {
    latlng mylatlng;
    mylatlng.lat=0;
    mylatlng.lng=0;
    QString myqth;
    auto qthLen = qth.size();
    if (qthLen < 4)  myqth = qth.left(2).toUpper() + "55LL55LL";
    else if (qthLen < 6)  myqth = qth.left(4).toUpper() + "LL55LL";
    else if (qthLen < 8)  myqth = qth.left(6).toUpper() + "55LL";
    else if (qthLen < 10) myqth+= qth.left(8).toUpper() + "LL";
    /* CE3TSK 2026-10-04: ten characters at most - l[] holds ten. A 12 character My Grid (IO91wm99aa00) was copied
       whole and its 11th and 12th ran past l[], smashing the stack (production aborted). Configuration::my_grid ()
       hands on 8 at most now; this cap keeps any other caller with a longer string from doing the same. */
    else myqth = qth.left(10).toUpper();
    if (_gridRe.match(myqth).hasMatch()) {
      int l [10];
      for(int i=0; i < 10 && i < myqth.length(); i++) l[i] = myqth.at(i).toLatin1() - 65; 
      l[2] += 17; 
      l[3] += 17;
      l[6] += 17; 
      l[7] += 17;
      mylatlng.lng = (l[0]*rad_0 + l[2]*rad_2 + l[4]*rad_4 + l[6]*rad_6 + (l[8]+0.5)*rad_8 - M_PI);
      mylatlng.lat = (l[1]*rad_1 + l[3]*rad_3 + l[5]*rad_5 + l[7]*rad_7 + (l[9]+0.5)*rad_9 - M_PI_2);
    }    
    return mylatlng;
}

int QsoHistory::Distance(latlng latlng1,latlng latlng2) {
    if ((latlng1.lat == 0 && latlng1.lng  == 0) || (latlng2.lat == 0 && latlng2.lng  == 0)) return 0;
    else {
        double dlon = latlng2.lng - latlng1.lng;
        double dlat = latlng2.lat - latlng1.lat;
        double a = qSin(dlat / 2.0) * qSin(dlat / 2.0) + qCos(latlng1.lat) *
                  qCos(latlng2.lat) * qSin(dlon / 2.0) * qSin(dlon / 2.0);
        double c = 2.0 * qAtan2(qSqrt(a), qSqrt(1.0 - a));
        return 6378.137 * c;
    }
}


int QsoHistory::remove(QString const& callsign)
{
  int ret=0;
  if (_working) {
    QString const key = Radio::base_callsign (callsign);
    QSO const old = _data.value(key);
    ret=_blackdata.remove(key);
    ret=_calldata.remove(key);
    ret=_data.remove(key);
    /* CE3TSK 2026-11-03 (TODO.md 3.-224): in the contest the grid he has sent is his exchange, not a value that can break a
       sequence: it stays known through a double click and a Halt Tx, for his report or final answering our call. With no
       status the entry is picked by nothing. Erasing him for good is remove () and forget (). */
    if (_contest.gridExchange && !old.grid.isEmpty ()) {
      QSO t;   // no call: which form of it he uses is for his next message to say (message ()'s "longer form" rule fills it)
      t.grid = old.grid;
      t.gridCall = old.gridCall;
      t.distance = old.distance;
      _data.insert(key,t);
    }
  }
  return ret;
}

/* CE3TSK: drop a station from the sequencer's candidate lists while leaving the operator's own
   blacklist entry alone - remove() erases that too. The contest's five minute skip fires by
   itself, every pass, so it must not quietly undo a deliberate Ctrl + right click. */
int QsoHistory::forget(QString const& callsign)
{
  int ret=0;
  if (_working) {
    ret=_calldata.remove(Radio::base_callsign (callsign));
    ret=_data.remove(Radio::base_callsign (callsign));
  }
  return ret;
}

int QsoHistory::blacklist(QString const& callsign)
{
  int ret=0;
  if (_working) {
    ret = _blackdata.value(Radio::base_callsign (callsign),ret);
    ret += 1;
    _blackdata.insert(Radio::base_callsign (callsign),ret);
  }
  return ret;
}

void QsoHistory::calllist(QString const& callsign, int level=-35, unsigned time=0)
{
  CALLED ret;
  ret.rep=-35;
  ret.time=0;
  if (_working) {
    ret = _calldata.value(Radio::base_callsign (callsign),ret);
    if(ret.rep < level || ret.time < time || ret.time - time > 43200) {
      ret.rep=level;
      ret.time=time;
      _calldata.insert(Radio::base_callsign (callsign),ret);
    }
  }
}

/* CE3TSK 2026-11-04 (TODO.md 3.-229): message () only ever raises a station's priority, so one logged during this session kept the rank
   he had before his QSO. In a contest that ranks a repeat last the log's word counts from his next line on; message () then raises it
   to what that line is worth. */
void QsoHistory::rankAsWorked (QString const& callsign)
{
  if (!_working) return;
  auto const it = _data.find (Radio::base_callsign (callsign));
  if (it != _data.end ()) it->priority = 0;
}

int QsoHistory::reset_count(QString const& callsign,Status status)
{
  int ret=0;
  if (_working) {
        QSO t;
        t = _data.value(Radio::base_callsign (callsign),t);
        if (t.call == callsign) {
            t.count = 0;
            if (status != NONE) t.status = status;
            _data.insert(Radio::base_callsign (callsign),t);
            ret = 1;
        }
  }
  return ret;
}

QsoHistory::Status QsoHistory::autoseq(QString &callsign, QString &grid, QString &rep, int &rx, int &tx, unsigned &time, int &count, int &prio, QString &mode)
{
    QsoHistory::Status ret = NONE;
    if (_working)
    {
      bool myas_active = as_active;
      int on_black = 0;
      if (callsign.length() > 2)
        {
          int hound = count;
          QSO t;
          t.status = NONE;
          t.rx = 0;
          t.tx = 0;
          t.s_rep = "";
          t.priority = 0;
          t = _data.value(Radio::base_callsign (callsign),t);
          if (t.status > NONE || t.rx > 0) {
            ret = t.status;
            prio = t.priority;
            mode = t.mode;
            if (hound == -1) {
              if(t.stx_c == SCALL && ret == RREPORT) count = 1;
              else count = t.count + 1;
            } else if(((t.tyyp.size () == 2 && t.tyyp != mycontinent_ && t.tyyp != _CQ.call.left(2) && t.tyyp != myprefix_ && (t.tyyp != "DX" || t.continent == mycontinent_)) || 
                    (t.tyyp.size () == 1 && t.tyyp != _CQ.call.left(1) && t.tyyp != myprefix_)) && (!_strictdirCQ || (!decode_priority::dxccClass (t.priority) && t.status != RCQ))) {
              count = 1;    
            } else count = t.count;
            if (t.grid.length() >3) grid = t.grid;
            if (!t.s_rep.isEmpty ()) rep = t.s_rep;
            if (t.rx >0) rx = t.rx;
            if ((ret == SRR73 || ret >= S73) && t.tx == _CQ.tx) tx = 1;
            else if (t.tx >0) tx = t.tx;
            time = t.b_time;
            if (hound == -1 && ret == RRR73) {
              t.status = FIN;
              _data.insert(Radio::base_callsign (callsign),t);
            }
          } else {
            rep = "";
            rx = 0;
            tx = 0;
            prio = 0;
          }
          myas_active = false;
//          as_active = false;
          return ret;
        }
      else
        { 
          algo=time;
          dist = 0;
          if (algo & 128) a_init=-1;
          else a_init=decode_priority::WantedCallOld;   // CE3TSK 2026-10-03: new ones only - above the wanted lists over no new tier
          if (algo & 64) b_init=-1;
          else if (algo & 256) b_init=decode_priority::NewCall + 1;   // CE3TSK 2026-10-03: higher than a new call
          else b_init=decode_priority::WantedCallOld;   // CE3TSK 2026-10-03: new ones only, as a_init
          if (myas_active && _data.size() > 0) { //my CQ answers && _CQ.count > 0 
            QSO tt,t;
            int priority = a_init;
            rep = "-60";
            dist = 0;
            Rrep = "-60";
            bool mycall = false;
            bool lastcalled = false;
            /* (2026-11-04, the operator) "the goal is to finish an ongoing QSO, and then only come prioritizations". With the DX box empty
               - we gave up on him - a later step of his, heard now, shows he heard us: only such stations are looked at. One who has
               had our RR73 or has the QSO in the log is not under way any more: he had it up to the Settings' count, and ranks last. */
            QStringList candidates = _data.keys ();
            if (_contest.finishesQsoFirst)
              {
                QStringList underWay;
                foreach (QString const& key, candidates)
                  {
                    QSO const q = _data.value (key);
                    if (_blackdata.value (key, 0) == 0 && q.time == max_r_time && !q.continent.isEmpty () && !q.doubtful && q.stx_c != NONE && q.stx_c < SRR73
                        && (q.status == RREPORT || q.status == RRREPORT || q.status == RRR || q.status == RRR73)
                        && !decode_priority::noNewTier (q.priority))
                      underWay << key;
                  }
                if (!underWay.isEmpty ()) candidates = underWay;
              }
            foreach(QString key,candidates) {
              on_black=_blackdata.value(key,0);
              tt=_data[key];
              if (on_black == 0 && tt.time == max_r_time && !tt.continent.isEmpty() && !tt.doubtful && (!lastcalled || tt.time == tt.b_time) &&
                  (tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT || tt.status == RRR || tt.status == RRR73 || 
                    ((tt.status == RCQ || tt.status == RFIN) && !mycall && !_contest.humanChoosesPartner && decode_priority::wanted (tt.priority)))) {
                if (!lastcalled && tt.time == tt.b_time) priority = a_init;
                if (tt.priority > priority || 
                      (priority > a_init && (((tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT) && !mycall) || (tt.priority == priority &&
                         ((!(algo & 32) && ((!(algo & 16) && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt())
                                            || (algo & 16 && ((tt.status == RCALL && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt() && Rrep == "-60")
                                                              ||(tt.status == RREPORT && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > Rrep.toInt()))))) 
                          || (algo & 32 && tt.distance > dist)))))) {
                  if(_CQ.tyyp.isEmpty () || (_strictdirCQ && decode_priority::ourDirectionWaived (tt.priority)) || _CQ.tyyp == tt.continent || _CQ.tyyp == tt.mpx || tt.call.startsWith(_CQ.tyyp) || (_CQ.tyyp == "DX" && tt.continent != mycontinent_)) {
                    t = tt;
                    if (tt.time == tt.b_time) lastcalled = true;
                    if (tt.status == RCALL || tt.status == RREPORT) mycall = true;
                    priority = tt.priority;
                    prio = tt.priority;
                    ret = tt.status;
                    callsign = tt.call;
                    count = tt.count;
                    dist = tt.distance;
//                    if (tt.grid.length() >3) grid = tt.grid;
                    grid = tt.grid;
                    mode = tt.mode;
                    /* CE3TSK 2026-12-18 (TODO.md 3.-397): Rrep is the report of the station picked now - the best one among
                       the stations of its priority - and nothing else. It used to be kept when a station of a HIGHER priority
                       took the place: a stronger report from a lower priority, looked at first, then held a report of the
                       higher one back, and a caller of that priority was answered before a station that had sent us a report
                       - in about one run of three, as QHash's order fell (test_reportpriority). With "Report message
                       priority" off Rrep is never read. */
                    Rrep = "-60";
                    if (!tt.s_rep.isEmpty ()) {
                      if (tt.status == RREPORT && (algo & 16)) Rrep = tt.s_rep;
                      rep = tt.s_rep;
                    }
                    if (tt.rx >0) rx = tt.rx;
                    if (tt.tx >0) tx = tt.tx;
                    time = tt.b_time;
                    myas_active = false;
                    as_active = false;
                  }
                }
              }
            }
            if (!myas_active) {
              return ret;    
            }
          }
          if (myas_active && _data.size() > 0) { //my CQ answers not answered 1-st time 
            QSO tt,t;
            int priority = a_init;
            rep = "-60";
            dist = 0;
            Rrep = "-60";
            bool mycall = false;
            bool lastcalled = false;
            foreach(QString key,_data.keys()) {
              on_black=_blackdata.value(key,0);
              tt=_data[key];
              if (on_black == 0 && ((tt.time - _CQ.time < 300 && tt.time >= 300) || (tt.time < 300 && tt.time - (_CQ.time - 86100) < 300))  && !tt.continent.isEmpty() && !tt.doubtful && (!lastcalled || tt.time == tt.b_time) &&
                  (tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT || tt.status == RRR || tt.status == RRR73 || 
                    ((tt.status == RCQ || tt.status == RFIN) && !mycall && !_contest.humanChoosesPartner && decode_priority::wanted (tt.priority)))) {
                if (!lastcalled && tt.time == tt.b_time) priority = a_init;
                if (tt.priority > priority || 
                      (priority > a_init && (((tt.status == RCALL || tt.status == RREPORT || tt.status == RRREPORT) && !mycall) || (tt.priority == priority &&
                         ((!(algo & 32) && ((!(algo & 16) && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt())
                                            || (algo & 16 && ((tt.status == RCALL && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt() && Rrep == "-60")
                                                              ||(tt.status == RREPORT && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > Rrep.toInt()))))) 
                          || (algo & 32 && tt.distance > dist)))))) {
                  if(_CQ.tyyp.isEmpty () || (_strictdirCQ && decode_priority::ourDirectionWaived (tt.priority)) || _CQ.tyyp == tt.continent || _CQ.tyyp == tt.mpx || tt.call.startsWith(_CQ.tyyp) || (_CQ.tyyp == "DX" && tt.continent != mycontinent_)) {
                    t = tt;
                    if (tt.time == tt.b_time) lastcalled = true;
                    if (tt.status == RCALL || tt.status == RREPORT) mycall = true;
                    priority = tt.priority;
                    prio = tt.priority;
                    ret = tt.status;
                    callsign = tt.call;
                    count = tt.count;
                    dist = tt.distance;
//                    if (tt.grid.length() >3) grid = tt.grid;
                    grid = tt.grid;
                    mode = tt.mode;
                    Rrep = "-60";   // CE3TSK 2026-12-18 (TODO.md 3.-397): as in the pass above
                    if (!tt.s_rep.isEmpty ()) {
                      if (tt.status == RREPORT && (algo & 16)) Rrep = tt.s_rep;
                      rep = tt.s_rep;
                    }
                    if (tt.rx >0) rx = tt.rx;
                    if (tt.tx >0) tx = tt.tx;
                    time = tt.b_time;
                    myas_active = false;
                    as_active = false;
                  }
                }
              }
            }
            if (!myas_active) {
              return ret;    
            }
          }

          if (algo&1 && myas_active && _data.size() > 0){ // their CQ answers
            QSO tt,t;
            int priority = b_init;
            rep = "-60";
            dist = 0;
            CALLED is_called;
            foreach(QString key,_data.keys()) {
              on_black=_blackdata.value(key,0);
              is_called.rep=-35;
              is_called.time=0;
              is_called=_calldata.value(key,is_called);
              tt=_data[key];
              if ((is_called.rep == -35 || is_called.rep < tt.s_rep.toInt() || (tt.b_time > 300 && tt.b_time - is_called.time > 300) || (tt.b_time <= 300 && is_called.time - tt.b_time < 86100)) && on_black == 0 && tt.time == max_r_time && (tt.status == RCQ || (tt.status == RFIN && tt.priority > 0)) && !tt.continent.isEmpty() && !tt.doubtful) {
//                printf("autosel:%s %d %d (%d,%d,%s,%d)\n",tt.call.toStdString().c_str(),ret,algo,tt.status,tt.priority,tt.s_rep.toStdString().c_str(),tt.distance);
                if (tt.priority > priority || 
                    (priority > b_init && tt.priority == priority && 
                    ((!(algo & 32) && !tt.s_rep.isEmpty () && tt.s_rep.toInt() > rep.toInt())
                    || (algo & 32 && tt.distance > dist)))) {
//                  printf("1\n");
                  if ((tt.tyyp.isEmpty () || tt.tyyp.size () > 2 || (_strictdirCQ && decode_priority::dxccClass (tt.priority)) || tt.tyyp == mycontinent_ || _CQ.call.startsWith(tt.tyyp) || tt.tyyp == myprefix_ || (tt.tyyp == "DX" && tt.continent != mycontinent_))
                      && (_CQ.tyyp.isEmpty () || _CQ.tyyp == tt.continent || (_strictdirCQ && decode_priority::ourDirectionWaived (tt.priority)) || tt.call.startsWith(_CQ.tyyp) || (_CQ.tyyp == "DX" && tt.continent != mycontinent_))) {
//                    printf("selected\n");
                    t = tt;
                    priority = tt.priority;
                    prio = tt.priority;
                    ret = tt.status;
                    callsign = tt.call;
                    count = tt.count;
                    dist = tt.distance;
//                    if (tt.grid.length() >3) grid = tt.grid;
                    grid = tt.grid;
                    mode = tt.mode;
                    if (!tt.s_rep.isEmpty ()) rep = tt.s_rep;
                    if (tt.rx >0) rx = tt.rx;
                    if (tt.tx >0) tx = tt.tx;
                    time = tt.b_time;
                  }
                }
              }
            }
            myas_active = false;
            as_active = false;
            return ret;    
            
          }
        }
    }
as_active = false;
return NONE;
}

QsoHistory::Status QsoHistory::log_data(QString const& callsign, unsigned &time, QString &rrep, QString &srep)
{
    if (_working)
    {
        QSO t;
        t.call = callsign;
        t.status = NONE;
        t.b_time = 0;
        t.r_rep = "";
        t.s_rep ="";
        t = _data.value(Radio::base_callsign (callsign),t);
        time = t.b_time;
        rrep = t.r_rep;
        srep = t.s_rep;        
        return t.status;
    } else return NONE;
}

void QsoHistory::time(unsigned time)
{
    if (_working) {
        max_r_time = time;
    }
}

/* CE3TSK 2026-10-02: see qsohistory.h */
QString QsoHistory::gridSentBy (QString const& callsign) const
{
    if (!_working) return {};
    auto const t = _data.constFind (Radio::base_callsign (callsign));
    return t != _data.constEnd () && t->gridCall == callsign ? t->grid : QString {};
}

bool QsoHistory::answeredIn (QString const& callsign, unsigned time) const
{
    if (!_working) return false;
    auto const t = _data.constFind (Radio::base_callsign (callsign));
    if (t == _data.constEnd () || t->time != time) return false;
    Status const s = t->srx_c;
    return s == RCALL || s == RREPORT || s == RRREPORT || s == RRR || s == RRR73 || s == R73;
}

QsoHistory::Status QsoHistory::status(QString const& callsign, QString &grid)
{
    if (_working)
    {
        QSO t;
        t.call = callsign;
        t.status = NONE;
        t.grid = "";
        t = _data.value(Radio::base_callsign (callsign),t);
        grid = t.grid;
        return t.status;
    } else return NONE;
}

QsoHistory::Status QsoHistory::lastHeard (QString const& callsign) const
{
    if (!_working) return NONE;
    auto const t = _data.constFind (Radio::base_callsign (callsign));
    return t != _data.constEnd () ? t->srx_c : NONE;
}

QsoHistory::Status QsoHistory::lastSent (QString const& callsign) const
{
    if (!_working) return NONE;
    auto const t = _data.constFind (Radio::base_callsign (callsign));
    return t != _data.constEnd () ? t->stx_c : NONE;
}

void QsoHistory::owndata(QString const& mycontinent, QString const& myprefix, QString const& mygrid, bool strictdirCQ)
{
    if (_working)
    {
        _strictdirCQ = !strictdirCQ;
        mycontinent_=mycontinent.trimmed();
        myprefix_ = myprefix;
        _mylatlng = fromQth(mygrid);
    }
}

void QsoHistory::rx(QString const& callsign,int freq)
{
    if (_working)
    {
        QSO t;
        t.call = callsign;
        t.status = NONE;
        t.rx = 0;
        t.time = 0;
        t = _data.value(Radio::base_callsign (callsign),t);
        if (t.time != max_r_time && t.rx != freq && freq > 0) {
            t.rx = freq;
            _data.insert(Radio::base_callsign (callsign),t);
        }
    }
}

/* CE3TSK: WW Digi contest mode. Deliberately not guarded by _working, it is a setting and
   must survive being set before or after init() clears the QSO data. */
void QsoHistory::contest (contest_rules::Rules const& rules) { _contest = rules; }

void QsoHistory::message(QString const& callsign, Status status, int priority, QString const& param, QString const& tyyp, QString const& continent, QString const& mpx, unsigned time, QString const& rep, int freq, QString const& mode, Doubt doubt, bool guess)
{
    if (_working)
    {
      /* CE3TSK: WW Digi contest - "CQ WW" names the contest, it is not a geographic
         direction. Left as a directive it matches no continent or prefix and autoselect
         silently skips every station calling CQ WW, ours included. */
      QString tyyp_ = tyyp;
      if (_contest.running && (tyyp_ == "WW" || (_contest.cqYbUndirected && tyyp_ == "YB"))) tyyp_ = "";
      if (status == SCQ)
        {
          _CQ.call = callsign;
          _CQ.status = status;
          _CQ.stx_p = _CQ.stx_c;
          _CQ.stx_c = status;
          _CQ.grid = param;
          _CQ.tyyp = tyyp_; /* CE3TSK */
          _CQ.continent = mycontinent_;
          _CQ.mpx = myprefix_;
          _CQ.time = _CQ.b_time = time;
          _CQ.tx = freq;
          _CQ.priority = priority;
          _CQ.count += 1;
          _CQ.mode = mode;
        }
      else
        {
          Status old_status = NONE;
          QSO t;
          t.status = NONE;
          t.srx_c = NONE;
          t.srx_p = NONE;
          t.stx_c = NONE;
          t.stx_p = NONE;
          t.count = 0;
          t.priority = 0;
          t.tx = 0;
          t.rx = 0;
          t.b_time = 0;
          t.call = callsign;
          t.time = 0;
          t.tyyp = "";
          t.continent = "";
          t.mpx = "";
          t.grid = "";
          t.r_rep = "";
          t.s_rep = "";
          t.distance = 0;
          t.mode = "";
          t = _data.value(Radio::base_callsign (callsign),t);
          /* CE3TSK 2026-11-03 (TODO.md 3.-222, 3.-223, 3.-224): WW Digi contest - his RR73 or RRR straight after our bare grid. His
             grid we hold, from his CQ, and he has ours: the exchange is complete and he has signed off, so it is answered with
             73 and logged, as WSJT-X does. It was dropped and we repeated the grid to a station gone. One decode puts a QSO in
             the log here, so only one to be trusted with that - no hint or a-priori guess, no likely phantom decode - and only
             within two minutes of our last call: a message much later answers nothing we sent. Late it may be: the sequencer
             may have given him up (N3RTW, 2026-08-30), so he is left fit to be picked again. */
          auto const hisFinalToOurCall = [&] {
            if (!_contest.gridExchange || t.status != SCALL || t.stx_c != SCALL || t.grid.isEmpty () || guess || DOUBT_SET == doubt) return false;
            int const apart = qAbs (int (time) - int (t.b_time));
            return qMin (apart, 86400 - apart) <= 120;
          };
          auto const takeHisFinal = [&] {
            if (t.r_rep.isEmpty ()) t.r_rep = rep;
            if (t.s_rep.isEmpty ()) t.s_rep = rep;
            if (t.continent.isEmpty ()) t.continent = continent.trimmed ();
            if (t.mpx.isEmpty ()) t.mpx = mpx;
            if (priority > t.priority) t.priority = priority;
            as_active = true;   // a pick looks only after a call to us: nothing else would wake it for him once he is given up
          };
          QString const known_grid = t.grid;        /* CE3TSK: see Doubt - a doubtful grid never replaces it */
          QString const known_gridCall = t.gridCall;
          int const known_distance = t.distance;
          /* CE3TSK 2026-10-19 (TODO.md 3.-139): his RR73 answering our RR73 is taken whenever it is decoded, as his 73
             is (R73 ranks above SRR73, RRR73 below it). Decoded after our next Tx began - a late decode or a background
             pass - it is older than that Tx's stamp, and the QSO stayed at SRR73: RR73 repeated to the count */
          if (time >= t.time || time == 0 || status >= t.status || status == RREPORT || (status == RRR73 && t.status == SRR73)) {
            if (status > NONE) {
              t.time = time;
              if(_CQ.time == 0) _CQ.time = time;
              if (status == SCALL || status == SREPORT || status == SRREPORT || status == SRR || status == SRR73 || status == S73) {
                  if (t.status == NONE && (status == SCALL || (status == SREPORT && tyyp == "S"))) {
                    t.status = RCQ;
                    t.srx_c = RCQ;
                  }
                  if (status == t.stx_c) { if (t.tx == freq) t.count += 1;}
                  else {
                    t.count = 1;
                  }
                  _CQ.count = 0;
              } else if (status > RCQ && status != t.srx_c) {
                t.count = 0;
              }
            }
            if (status == RCQ || status == RCALL || (t.call.length() < callsign.length() && callsign.contains(t.call)))
              {
                t.call=callsign;
              }
            t.mode = mode;
            switch (status)
            {
              case NONE:
                {
                  if (!param.isEmpty()) {
                    if (param != t.grid) t.gridCall = callsign;   /* CE3TSK: see gridSentBy () */
                    t.grid = param;
                    t.distance=Distance(_mylatlng,fromQth(param));
                  }
                  break;
                }
              case RFIN:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
  //                if (t.status <= SREPORT)
                  if (t.status <= SCQ || t.status == SCALL || (t.status == SREPORT && t.srx_p < RREPORT) || 
                      (t.status == RCALL && t.time != time) ||
                      (t.status > SCQ && t.status < SRR73 && ((t.time > 300 && t.time - t.b_time > 300) || (t.time <= 300 && t.b_time - t.time < 86100)))) // an attempt to support CQ and any other message reception from MSHV multislot operation mode
                    {
                      old_status = t.status;
                      t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (t.continent == "") t.tyyp = tyyp_; /* CE3TSK */
                      if (t.continent == "") t.continent = continent.trimmed();
                      if (t.mpx == "") t.mpx = mpx;
                      t.b_time = time;
                      t.s_rep = rep;
                      t.rx = freq;
                    }  
  //                max_r_time = time;
                  as_active = true;
                  break;
                }
              case RCQ:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
  //                if (t.status <= SREPORT)
                  if (t.status <= SCQ || t.status == SCALL || (t.status == SREPORT && t.srx_p < RREPORT) || 
                      (t.status == RCALL && t.time != time) ||
                      (t.status > SCQ && t.status < SRR73 && ((t.time > 300 && t.time - t.b_time > 300) || (t.time <= 300 && t.b_time - t.time < 86100)))) // an attempt to support CQ and any other message reception from MSHV multislot operation mode
                    {
                      old_status = t.status;
                      t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (!param.isEmpty()) {
                        if (param != t.grid) t.gridCall = callsign;   /* CE3TSK: see gridSentBy () */
                        t.grid = param;
                        t.distance=Distance(_mylatlng,fromQth(param));
                      }
                      t.tyyp = tyyp_; /* CE3TSK */
                      t.continent = continent.trimmed();
                      t.mpx = mpx;
                      t.b_time = time;
                      t.s_rep = rep;
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  as_active = true;
                  break;
                }
              case RCALL:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  old_status = t.status;
                  t.status = status;
                  t.priority = priority;
                  if (!param.isEmpty()) {
                    if (param != t.grid) t.gridCall = callsign;   /* CE3TSK: see gridSentBy () */
                    t.grid = param;
                    t.distance=Distance(_mylatlng,fromQth(param));
                  }
                  t.continent = continent.trimmed();
                  t.mpx = mpx;
                  t.b_time = time;
                  t.s_rep = rep;
                  /* CE3TSK: WW Digi contest - no signal report is ever received, but the
                     RRR/RR73/73 states refuse to advance while r_rep is empty. Record the
                     SNR we measured of his signal rather than his grid: the grid is already
                     kept in t.grid for the ADIF gridsquare, and this way rst_rcvd gets a
                     real signal value instead of a locator. Set here beside s_rep, not in
                     the param branch above: the value is the SNR and has nothing to do with
                     whether he sent a grid. */
                  if (_contest.gridExchange) t.r_rep = rep;
                  t.rx = freq;
  //                max_r_time = time;
                  as_active = true;
                  break;
                }
              case SCALL:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
  //                if (t.status <= SCALL ) {
                    old_status = t.status;
                    t.status = status;
                    t.b_time = time;
                    t.tx = freq;
                    /* CE3TSK: WW Digi contest - nothing to record here. s_rep must keep the
                       SNR measured of his signal so that it reaches the log as rst_sent;
                       the grid we sent is our own and is logged as my_gridsquare. */
  //                }
                  break;
                            }
              case RREPORT:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if (t.status < FIN) {
                      t.s_rep = rep;
                      old_status = t.status;
                      if (t.status == SREPORT)
                        t.status = RRREPORT;
                      else
                        t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (t.continent.isEmpty ()) t.continent = continent.trimmed();
                      if (t.mpx.isEmpty ()) t.mpx = mpx;
                      t.r_rep = param;
                      if (old_status < SCQ || t.stx_c == NONE) t.b_time = time;
                      t.rx = freq;
      //                max_r_time = time;
                      as_active = true;
                  }
                  break;
                }
              case SREPORT:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status <= SREPORT ) {
                    t.s_rep = param;
                    old_status = t.status;
                    t.status = status;
                    t.tx = freq;
                    if (old_status < SCQ || tyyp == "S") t.b_time = time;
                  }
                  break;
                }
              case RRREPORT:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  /* CE3TSK: WW Digi contest - our exchange goes out in Tx1/Tx2 as a bare
                     grid, which is recorded as SCALL, so requiring SREPORT here would
                     reject his "R GRID" and stall the QSO. */
                  /* CE3TSK 2026-10-24 (TODO.md 3.-205): and in FT8, FT4 and FT2 his R-report straight back to our call,
                     the plain report skipped - taken as WSJT-X 3.0.2 takes it (at REPLYING an "R..." answers with Tx4).
                     It was dropped: the line's own answer sent RR73 and logged him, and the next transmission went back
                     to the call - JA5CEX's VK8SSB 2026-09-25: PM74, RR73, PM74, RR73, PM74. */
                  if (t.status < FIN && (t.stx_c >= SREPORT || ((_contest.gridExchange || messages_77bit (mode)) && t.stx_c >= SCALL))) {   /* 2026-11-17: MSK144, the same messages */
                      old_status = t.status;
                      t.status = status;
                      if (priority > t.priority) t.priority = priority;
                      if (t.continent.isEmpty ()) t.continent = continent.trimmed();
                      if (t.mpx.isEmpty ()) t.mpx = mpx;
                      /* CE3TSK: WW Digi contest - param is his 4 character grid, not a
                         signal report, so it goes to t.grid for the ADIF gridsquare while
                         the reports keep the SNR we measured of his signal. s_rep is
                         refreshed here as well because a double click on the callsign wipes
                         the history entry, and nothing else would fill it again in a
                         contest QSO where no report is ever exchanged. */
                      if (_contest.gridExchange) {
                        t.r_rep = rep;
                        t.s_rep = rep;
                        if (t.grid.isEmpty () && param.length () == 4 && param != "RR73"
                            && _gridRe.match(param).hasMatch()) {
                          if (param != t.grid) t.gridCall = callsign;   /* CE3TSK: see gridSentBy () */
                          t.grid = param;
                          t.distance = Distance(_mylatlng,fromQth(param));
                        }
                      } else {
                        t.r_rep = param;
                      }
                      if (old_status < SCQ || t.stx_c == NONE) t.b_time = time;
                      t.rx = freq;
      //                max_r_time = time;
                      as_active = true;
                  }
                  break;
                }
              case SRREPORT:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if(t.status <= SRREPORT) {
                    /* CE3TSK: WW Digi contest - param is the grid we sent, our own exchange,
                       already logged as my_gridsquare. Keep s_rep on the SNR measured of his
                       signal so that rst_sent is a real report. */
                    if (!_contest.gridExchange) t.s_rep = param;
                    old_status = t.status;
                    t.status = status;
                    t.tx = freq;
                    if (old_status < SCQ) t.b_time = time;
                  }
                  break;
                }
              case RRR:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if (hisFinalToOurCall ()) takeHisFinal ();
                  if (!t.r_rep.isEmpty () && !t.s_rep.isEmpty () && t.status < FIN)
                    {
                      old_status = t.status;
                      t.status = status;
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  break;
                }
              case SRR:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status <= SRR ) {
                    old_status = t.status;
                    t.status = status;
                    t.tx = freq;
                  }
                  break;
                }
              case RRR73:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  bool const signedOffOurCall = hisFinalToOurCall ();
                  if (signedOffOurCall) takeHisFinal ();
                  if(signedOffOurCall || (!t.r_rep.isEmpty () && !t.s_rep.isEmpty () && t.status >= SREPORT))
                    {
                      if (t.status == SRR73 || (t.srx_p != RRR73 && t.status == FIN))
                        {
                          old_status = t.status;
                          t.status = FIN;
                          t.priority = 0;
                        }
                      else 
                        {
                          old_status = t.status;
                          t.status = status;
                        }
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  break;
                }
              case SRR73:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status == RRR73 || t.status == R73 || t.status == FIN)
                    {
                      old_status = t.status;
                      t.status = FIN;
                      t.priority = 0;
                    }
                  else
                    {
                      old_status = t.status;
                      t.status = status;
                    }
                  t.tx = freq;
                  break;
                }
              case R73:
                {
                  t.srx_p = t.srx_c;
                  t.srx_c = status;
                  if(!t.r_rep.isEmpty () && !t.s_rep.isEmpty () && t.status >= SREPORT)
                    {
                      if (t.status == SRR73 || t.status == S73 || t.status == FIN)
                        {
                          old_status = t.status;
                          t.status = FIN;
                          t.priority = 0;
                        }
                      else
                        {
                          old_status = t.status;
                          t.status = status;
                        }
                      t.rx = freq;
                    }
  //                max_r_time = time;
                  break;
                }
              case S73:
                {
                  t.stx_p = t.stx_c;
                  t.stx_c = status;
                  if (t.status == RRR73 || t.status == R73 || t.status == FIN)
                    {
                      old_status = t.status;
                      t.status = FIN;
                      t.priority = 0;
                    }
                  else
                    {
                      old_status = t.status;
                      t.status = status;
                    }
                  t.tx = freq;
                  break;
                }
              default:
                {
                  old_status = t.status;
                  t.status = status;
                  break;
                }
            }
            /* CE3TSK: the QSO's start belongs to this record, and is filled once by the first
               message that engages the station - whatever kind it is. The eight b_time
               assignments above only fire on the opening statuses (SCALL, SREPORT, RCALL and
               friends), so a QSO first seen at RRR73 - a partner picked up late, after the
               sequencer had let go - kept 0, and the logger wrote it as midnight
               (WW_DIGI_CONTEST_SUPPORT 6b: JR5JEU, ZL3TE). Fill-once: it can only fill a gap,
               never move a start already recorded, so no existing QSO changes. RCQ and RFIN are
               excluded on purpose - merely hearing him call CQ does not start a QSO. */
            if (t.b_time == 0 && status >= RCALL) t.b_time = time;
            if (DOUBT_CLEAR == doubt) {t.doubtful = false; t.clean_time = time;}   /* CE3TSK: see Doubt */
            else if (DOUBT_SET == doubt) {
              /* the grid of a likely phantom decode must not replace one we know: it would reach the DX Grid box
                 and the log. With none known it is kept - a WW Digi traveller's exchange is his real grid. */
              if (!known_grid.isEmpty ()) {t.grid = known_grid; t.gridCall = known_gridCall; t.distance = known_distance;}
              if (t.clean_time != time) t.doubtful = true;
            }
            _data.insert(Radio::base_callsign (callsign),t);
          }
          
        }
    }
      
}     
      

