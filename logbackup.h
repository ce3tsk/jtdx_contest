// -*- Mode: C++ -*-
/* CE3TSK 2026-12-13 (TODO.md 3.-388, LOG_BACKUP_PLAN.md; the idea is Yoshi JP1LRT's): backups of the ADIF logs, zipped -
   at the program's start, at its normal close and before File > "Erase QSO LOG file wsjtx_log.adi" removes the log.

   Which logs: wsjtx_log.adi and every contest log of the data folder (wsjtx_<profile>-<period>_log.adi, as
   contestsession.h names them and as the names of before were). Where: the folder log_backup beside them. A backup is a
   ZIP of one entry - the log under its own name - called <the log's name without .adi>_<yyyyMMdd_HHmmss, UTC>.adi.zip.
   Ten versions of the main log are kept and three of every other log (the operator, 2026-12-13: "let's keep 10 for the
   main log and leave it at 3 for the others").

   What it never does: touch a log. A log is opened for reading and nothing else - not renamed, not replaced, not
   shortened, not locked - so a hard link that makes one file of this program's log and another program's stays what
   it is.

   The rules, each a function here so that test_logbackup can hold it:
   - a log another program is writing is no snapshot: its size and time before the read and behind it must agree, and
     its text must end behind a record; else it is read again, `looks` times in all, `look_wait_ms` apart. Still
     changing: no backup this time, the older ones stay. A log that stands still and does not end behind a record is
     taken as it is - that is the file's own state;
   - no backup when the backup made LAST holds the log: the same length and CRC-32, read from the end of that ZIP,
     its directory - nothing is inflated for it. The last by its place in the order of making (below), not by its
     name: a name is the clock's word, and a computer whose clock was wrong for an hour would else make a backup at
     every start and close with nothing logged. And the last alone, not any: a log put back as the OLDEST backup
     holds it is a new version - held against any backup it got none, and the old one went with the next (the
     second review of the change, reproduced: File > Erase behind such a log, and it was in no backup a session
     later);
   - a backup is written under a name of its own (.part), put on the disk (not left in the system's memory: a power
     cut behind the renaming left an empty file with a backup's name), read back whole and compared with what was
     read from the log, and only then given its name; a name that exists is never written over;
   - a backup knows its place in the order the backups were made: a number in its ZIP's comment, one more than the
     last. The time in the name is for the operator; it is the clock's word, and a clock goes back;
   - only behind a backup made and proved are older ones removed - of THAT log, by this program's names alone, files
     only, no link, nothing read-only (savepurge.h's rule): all but the ten (three) made last, by their places in
     that order. By the names' times - the first version - a backup made with the clock set back was the oldest
     where it was the newest, and went with the next one: the backup that File > Erase had made, and with it the
     erased log's last QSOs (the review of the change, reproduced). A backup without a place (a ZIP of this
     program's name that it did not make) is older than every one that has one. A .part that another start left
     behind goes with them once it is a day old - never a younger one, which may be a start's that is still at work;
   - where the log is to go on the strength of a backup - File > Erase - a backup that says it holds the log is read
     whole, inflated and its CRC checked: its directory alone, at its end, says so of a backup whose body is broken
     too (the review, reproduced). At a start and a close the directory is enough, as it was decided.

   Qt Core and the zlib built into the program (contrib/zlib/); no GUI: test_logbackup drives it on a folder of its own. */

#ifndef LOGBACKUP_H
#define LOGBACKUP_H

#include <algorithm>
#include <functional>
#include <QByteArray>
#include <QDateTime>
#include <QDir>
#include <QList>
#include <QLocale>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

namespace log_backup
{
  char const * const folder {"log_backup"};
  char const * const main_log {"wsjtx_log.adi"};
  char const * const zip_comment {"JTDX_contest log backup"};
  int const keep_main {10};                        // versions kept of the main log ...
  int const keep_other {3};                        // ... and of every other log
  qint64 const max_log {500LL * 1024 * 1024};      // a log larger than this is not read into memory
  int const looks {4};                             // a log that changes under the read is looked at this often ...
  int const look_wait_ms {500};                    // ... this far apart
  int const stale_seconds {86400};                 // an unfinished backup (.part) older than this is nobody's work any more

  // ---- which files are a log ----
  // the main log, or a contest log by its name: wsjtx_<profile>-<yyyy[-MM[-dd[-n]]]>_log.adi. Exactly so: no copy made
  // by hand (wsjtx_log.adi.bak-..., wsjtx_log_save.adi, wsjtx_ww-digi-2026_log.adi.org) is one
  inline bool is_log (QString const& name)
  {
    static QRegularExpression const contest {R"(^wsjtx_.+-\d{4}(-(0[1-9]|1[0-2])(-\d{2}(-([2-9]|[1-9]\d+))?)?)?_log\.adi$)"};
    return name == QLatin1String {main_log} || contest.match (name).hasMatch ();
  }

  inline int keep (QString const& logName) { return logName == QLatin1String {main_log} ? keep_main : keep_other; }

  // ---- a backup's name ----
  // the digits are ASCII whatever the locale (contestprofile.h's backup_path () has the reason)
  inline QString backup_name (QString const& logName, QDateTime const& when)
  {
    return logName.left (logName.size () - 4) + '_' + QLocale::c ().toString (when.toUTC (), "yyyyMMdd_HHmmss") + ".adi.zip";
  }

  // the log a backup's name belongs to and the time in it; false for any other name - a time that does not exist too
  inline bool parse_backup (QString const& name, QString * logName, QDateTime * when)
  {
    static QRegularExpression const form {R"(^(.+)_(\d{8})_(\d{6})\.adi\.zip$)"};
    auto const m = form.match (name);
    if (!m.hasMatch ()) return false;
    // each asked by itself: a date with a time that is none makes a valid QDateTime, at midnight
    QDate const day {QDate::fromString (m.captured (2), "yyyyMMdd")};
    QTime const time {QTime::fromString (m.captured (3), "HHmmss")};
    if (!day.isValid () || !time.isValid ()) return false;
    QDateTime const t {day, time, Qt::UTC};
    QString const log {m.captured (1) + ".adi"};
    if (!is_log (log)) return false;
    if (logName) *logName = log;
    if (when) *when = t;
    return true;
  }

  // of the names in the backup folder, the backups of `logName`, newest first by the time in the name
  inline QStringList backups_of (QStringList const& names, QString const& logName)
  {
    QStringList own;
    for (auto const& n : names)
      {
        QString log;
        if (parse_backup (n, &log, nullptr) && log == logName) own << n;
      }
    // one log's names differ in their time alone, and that sorts as text
    std::sort (own.begin (), own.end (), [] (QString const& a, QString const& b) { return a > b; });
    return own;
  }

  // a backup and its place in the order the backups were made: the number in its ZIP's comment, 0 when it has none
  struct Made
  {
    QString name;
    qint64 place;
  };

  // the backup made last: the one of the highest place - of those of one place the one named last; "" where none is
  inline QString made_last (QList<Made> const& backups)
  {
    QString name;
    qint64 place {-1};
    for (auto const& b : backups)
      if (b.place > place || (b.place == place && b.name > name)) { place = b.place; name = b.name; }
    return name;
  }

  // the place of the next backup: one behind the last
  inline qint64 next_place (QList<Made> const& backups)
  {
    qint64 last {0};
    for (auto const& b : backups) last = qMax (last, b.place);
    return last + 1;
  }

  // which of a log's backups go when `keep` stay: all but the `keep` made last - by their places; those of one place
  // (no place: not of this program's making) by the time in their names
  inline QStringList to_remove (QList<Made> backups, int keep)
  {
    std::sort (backups.begin (), backups.end (), [] (Made const& a, Made const& b) { return a.place != b.place ? a.place > b.place : a.name > b.name; });
    QStringList out;
    for (int i = qMax (0, keep); i < backups.size (); ++i) out << backups[i].name;
    return out;
  }

  // a start's unfinished backup of `logName` (its name + ".part") that is past its day: `modified` against `now`
  inline bool stale_part (QString const& name, QString const& logName, QDateTime const& modified, QDateTime const& now)
  {
    if (!name.endsWith (QLatin1String {".part"})) return false;
    QString log;
    return parse_backup (name.left (name.size () - 5), &log, nullptr) && log == logName
           && modified.isValid () && modified.toUTC () < now.toUTC ().addSecs (-stale_seconds);
  }

  // ---- a snapshot ----
  // the text ends behind a record - or behind the header of a log that holds none yet: "<eor>" or "<eoh>", any case,
  // then blanks and line ends at the most
  inline bool ends_behind_record (QByteArray const& text)
  {
    int n {text.size ()};
    while (n > 0 && (' ' == text[n - 1] || '\n' == text[n - 1] || '\r' == text[n - 1] || '\t' == text[n - 1])) --n;
    if (n < 5) return false;
    QByteArray const tail {text.mid (n - 5, 5).toLower ()};
    return tail == "<eor>" || tail == "<eoh>";
  }

  /* what a look at a log says. `same` - its size and time behind the read are those before it, and the bytes read are
     that size; `ended` - ends_behind_record (); `asBefore` - size and time are the look before's (false at the first
     look); `last` - no look follows. Whole: a snapshot. Again: look once more. Changing: it was being written to the
     end - no backup this time. A log that does not end behind a record is taken only once it has stood still from one
     look to the next. */
  enum class Look {Whole, Again, Changing};
  inline Look judge (bool same, bool ended, bool asBefore, bool last)
  {
    if (same && (ended || asBefore)) return Look::Whole;
    return last ? Look::Changing : Look::Again;
  }

  // ---- the ZIP (logbackup.cpp) ----
  quint32 crc_of (QByteArray const& data);
  // a ZIP of one entry `name` holding `data`, deflated (stored when that is no smaller), its time `modified`, the
  // archive's comment zip_comment and behind it `place`, the backup's place in the order of making (none for 0);
  // empty with `error` when it cannot be made
  QByteArray zip_one (QByteArray const& name, QByteArray const& data, QDateTime const& modified, qint64 place, QString * error);
  // the first entry of a ZIP's directory: its name, CRC-32 and length - and the place in the archive's comment (0: none
  // there, or not this program's comment); false when `zip` is none. `zip` may be the file's end alone, `base` bytes
  // into it - the directory stands there
  bool zip_first_entry (QByteArray const& zip, QByteArray * name, quint32 * crc, quint32 * size, qint64 base = 0, qint64 * place = nullptr);
  int const zip_end_bytes {66 * 1024};   // a ZIP's end record is within its last 64 kB and 22 bytes
  // the entry `name` of a ZIP, inflated and its CRC checked; empty with `error`
  QByteArray zip_read (QByteArray const& zip, QByteArray const& name, QString * error);

  // ---- a backup ----
  enum class Outcome
  {
    Made,        // a new backup stands, read back and proved
    Unchanged,   // the backup made last holds the log as it is
    Nothing,     // no log, or an empty one: nothing to keep
    Changing,    // another program was writing it: none this time
    Failed       // why says what
  };
  enum class Why {None, LogNotRead, FolderNotWritten, NotReadBack};

  struct Result
  {
    QString log;                // the log's name
    Outcome outcome {Outcome::Nothing};
    Why why {Why::None};
    QString detail;             // the system's word for a failure, or the name that would not be written
    QString backup;             // the backup's name: the new one (Made) or the last made, which holds the log (Unchanged)
    qint64 bytes {0};           // the log's
    qint64 zipBytes {0};        // the backup's
    QStringList removed;        // the older backups removed behind this one
  };

  // how: a backup read whole where the log is to go on the strength of it - and for tests the wait between two looks
  // (and what happens to the log meanwhile), and the limits
  struct Options
  {
    bool prove {false};               // a backup that says it holds the log is read whole and held against it (Erase)
    std::function<void (int)> wait;   // not set: the thread sleeps
    std::function<void ()> read;      // called behind each read of the log, before the look that follows it: a writer's place
    int looks {log_backup::looks};
    int waitMs {log_backup::look_wait_ms};
    qint64 maxLog {log_backup::max_log};
  };

  // a log is safe to erase when its content is kept or there is none: never behind a backup that was not made
  inline bool kept (Outcome o) { return Outcome::Made == o || Outcome::Unchanged == o || Outcome::Nothing == o; }
  inline bool failed (Outcome o) { return Outcome::Failed == o; }

  // the logs of a data folder, the main one first, then by name: files only, a link to a file followed
  QStringList logs_of (QDir const& dataDir);
  // one log backed up (or not: the outcome says); nothing of the data folder but the backup folder is written to
  Result back_up (QDir const& dataDir, QString const& logName, QDateTime const& now, Options const& options = Options {});
  // every log of the data folder
  QList<Result> run (QDir const& dataDir, QDateTime const& now, Options const& options = Options {});

  // the debug record's line for a result (ALL.TXT; English, as every line there)
  inline QString debug_line (Result const& r)
  {
    QString const head {"Log backup: " + r.log};
    switch (r.outcome)
      {
      case Outcome::Made:
        return head + QString {", %1 bytes -> %2, %3 bytes"}.arg (r.bytes).arg (r.backup).arg (r.zipBytes)
               + (r.removed.isEmpty () ? QString {} : "; removed " + r.removed.join (", "));
      case Outcome::Unchanged: return head + ", unchanged since " + r.backup;
      case Outcome::Nothing: return head + ", nothing to keep";
      case Outcome::Changing: return head + ", not made: the log was being written";
      case Outcome::Failed: break;
      }
    char const * const what {Why::LogNotRead == r.why ? "the log could not be read"
                             : Why::FolderNotWritten == r.why ? "the backup folder could not be written"
                             : "the backup did not read back as written"};
    return head + ", NOT MADE: " + what + (r.detail.isEmpty () ? QString {} : " (" + r.detail + ")");
  }
}

#endif
