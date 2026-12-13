// CE3TSK 2026-12-13 (TODO.md 3.-388, LOG_BACKUP_PLAN.md): backups of the ADIF logs, zipped - see logbackup.h
#include "logbackup.h"

#include <algorithm>
#include <cerrno>
#include <QFile>
#include <QFileInfo>
#include <QThread>
#include "contrib/zlib/zlib.h"   // zlib 1.4, built in with Z_PREFIX (contrib/zlib/JTDX_CONTEST.txt)
#ifdef Q_OS_WIN
#include <io.h>                  // _commit
#else
#include <fcntl.h>
#include <unistd.h>              // fsync
#endif

namespace log_backup
{
  namespace
  {
    void p16 (QByteArray& b, quint32 v) { b.append (char (v & 0xff)); b.append (char ((v >> 8) & 0xff)); }
    void p32 (QByteArray& b, quint32 v) { p16 (b, v & 0xffff); p16 (b, (v >> 16) & 0xffff); }
    quint32 u16 (QByteArray const& b, qint64 at) { return static_cast<quint8> (b[int (at)]) | (static_cast<quint8> (b[int (at + 1)]) << 8); }
    quint32 u32 (QByteArray const& b, qint64 at) { return u16 (b, at) | (u16 (b, at + 2) << 16); }

    // where a ZIP's directory ends: the record's place, or -1 (its signature within the last 64 kB and 22 bytes)
    qint64 end_record (QByteArray const& zip)
    {
      qint64 const n {zip.size ()};
      for (qint64 at = n - 22; at >= 0 && at >= n - 22 - 65535; --at)
        if (0x06054b50u == u32 (zip, at)) return at;
      return -1;
    }
  }

  quint32 crc_of (QByteArray const& data)
  {
    return quint32 (crc32 (0L, reinterpret_cast<Bytef const *> (data.constData ()), static_cast<uInt> (data.size ())));
  }

  QByteArray zip_one (QByteArray const& name, QByteArray const& data, QDateTime const& modified, qint64 place, QString * error)
  {
    auto const fail = [error] (char const * why) { if (error) *error = QString::fromLatin1 (why); return QByteArray {}; };
    if (name.isEmpty () || name.size () > 0xffff) return fail ("no name for the entry");
    if (data.size () > max_log) return fail ("too large for a backup");
    // deflated - a raw stream, as a ZIP holds it
    QByteArray packed;
    {
      z_stream z {};
      if (Z_OK != deflateInit2 (&z, 6, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY)) return fail ("zlib would not start");
      packed.resize (int (deflateBound (&z, uLong (data.size ()))) + 64);
      z.next_in = reinterpret_cast<Bytef *> (const_cast<char *> (data.constData ()));
      z.avail_in = uInt (data.size ());
      z.next_out = reinterpret_cast<Bytef *> (packed.data ());
      z.avail_out = uInt (packed.size ());
      int const r {deflate (&z, Z_FINISH)};
      uLong const out {z.total_out};
      deflateEnd (&z);
      if (Z_STREAM_END != r) return fail ("zlib did not finish");
      packed.resize (int (out));
    }
    bool const stored {packed.size () >= data.size ()};   // nothing gained: the bytes as they are
    QByteArray const& body = stored ? data : packed;
    quint32 const method {stored ? 0u : 8u}, crc {crc_of (data)};
    // the entry's time, as a ZIP writes one: local time, two seconds to a count, no year before 1980
    QDateTime const t {modified.isValid () ? modified.toLocalTime () : QDateTime {QDate {1980, 1, 1}, QTime {0, 0}}};
    int const year {qBound (1980, t.date ().year (), 2107)};
    quint32 const dosDate {quint32 (((year - 1980) << 9) | (t.date ().month () << 5) | t.date ().day ())};
    quint32 const dosTime {quint32 ((t.time ().hour () << 11) | (t.time ().minute () << 5) | (t.time ().second () / 2))};

    QByteArray zip;
    zip.reserve (body.size () + 2 * name.size () + 200);
    // the entry's own header
    p32 (zip, 0x04034b50u); p16 (zip, 20); p16 (zip, 0); p16 (zip, method); p16 (zip, dosTime); p16 (zip, dosDate);
    p32 (zip, crc); p32 (zip, quint32 (body.size ())); p32 (zip, quint32 (data.size ()));
    p16 (zip, quint32 (name.size ())); p16 (zip, 0);
    zip += name;
    zip += body;
    // the directory: the one entry
    quint32 const dir {quint32 (zip.size ())};
    p32 (zip, 0x02014b50u); p16 (zip, 20); p16 (zip, 20); p16 (zip, 0); p16 (zip, method); p16 (zip, dosTime); p16 (zip, dosDate);
    p32 (zip, crc); p32 (zip, quint32 (body.size ())); p32 (zip, quint32 (data.size ()));
    p16 (zip, quint32 (name.size ())); p16 (zip, 0); p16 (zip, 0); p16 (zip, 0); p16 (zip, 0); p32 (zip, 0); p32 (zip, 0);
    zip += name;
    quint32 const dirSize {quint32 (zip.size ()) - dir};
    // and its end, with the archive's comment - and the backup's place in the order of making behind it
    QByteArray const comment {place > 0 ? QByteArray {zip_comment} + ' ' + QByteArray::number (place) : QByteArray {zip_comment}};
    p32 (zip, 0x06054b50u); p16 (zip, 0); p16 (zip, 0); p16 (zip, 1); p16 (zip, 1); p32 (zip, dirSize); p32 (zip, dir);
    p16 (zip, quint32 (comment.size ()));
    zip += comment;
    return zip;
  }

  bool zip_first_entry (QByteArray const& zip, QByteArray * name, quint32 * crc, quint32 * size, qint64 base, qint64 * place)
  {
    qint64 const n {zip.size ()}, eocd {end_record (zip)};
    if (eocd < 0 || 0 == u16 (zip, eocd + 10)) return false;
    qint64 const cd {qint64 (u32 (zip, eocd + 16)) - base};   // where the directory starts in what was given
    if (cd < 0 || cd + 46 > n || 0x02014b50u != u32 (zip, cd)) return false;
    quint32 const nlen {u16 (zip, cd + 28)};
    if (cd + 46 + nlen > n) return false;
    if (0xffffffffu == u32 (zip, cd + 24)) return false;   // a ZIP64 entry: not one of ours
    if (name) *name = zip.mid (int (cd + 46), int (nlen));
    if (crc) *crc = u32 (zip, cd + 16);
    if (size) *size = u32 (zip, cd + 24);
    if (place)
      {
        // the number behind this program's comment, and nothing else: another comment, or none, is no place
        *place = 0;
        QByteArray const comment {zip.mid (int (eocd + 22), int (u16 (zip, eocd + 20)))};
        QByteArray const head {QByteArray {zip_comment} + ' '};
        bool ok {false};
        qint64 const n {comment.startsWith (head) ? comment.mid (head.size ()).toLongLong (&ok) : 0};
        if (ok && n > 0) *place = n;
      }
    return true;
  }

  QByteArray zip_read (QByteArray const& zip, QByteArray const& name, QString * error)
  {
    auto const fail = [error] (char const * why) { if (error) *error = QString::fromLatin1 (why); return QByteArray {}; };
    qint64 const n {zip.size ()}, eocd {end_record (zip)};
    if (eocd < 0) return fail ("not a ZIP");
    quint32 const entries {u16 (zip, eocd + 10)};
    qint64 cd {u32 (zip, eocd + 16)};
    for (quint32 e = 0; e < entries; ++e)
      {
        if (cd + 46 > n || 0x02014b50u != u32 (zip, cd)) return fail ("a broken ZIP directory");
        quint32 const method {u16 (zip, cd + 10)}, crc {u32 (zip, cd + 16)}, csize {u32 (zip, cd + 20)}, usize {u32 (zip, cd + 24)};
        quint32 const nlen {u16 (zip, cd + 28)}, xlen {u16 (zip, cd + 30)}, clen {u16 (zip, cd + 32)};
        qint64 const local {u32 (zip, cd + 42)};
        if (cd + 46 + nlen > n) return fail ("a broken ZIP directory");
        if (zip.mid (int (cd + 46), int (nlen)) == name)
          {
            if (0xffffffffu == csize || 0xffffffffu == usize) return fail ("a ZIP64 entry");
            if (static_cast<qint64> (usize) > max_log) return fail ("the entry is larger than any log");
            if (local + 30 > n || 0x04034b50u != u32 (zip, local)) return fail ("a broken ZIP entry");
            qint64 const data {local + 30 + u16 (zip, local + 26) + u16 (zip, local + 28)};
            if (data + csize > n) return fail ("a cut ZIP");
            QByteArray out;
            if (0 == method)
              {
                if (csize != usize) return fail ("a stored entry of two lengths");
                out = zip.mid (int (data), int (csize));
              }
            else if (8 == method)
              {
                out.resize (int (usize));
                z_stream z {};
                if (Z_OK != inflateInit2 (&z, -MAX_WBITS)) return fail ("zlib would not start");
                z.next_in = reinterpret_cast<Bytef *> (const_cast<char *> (zip.constData () + data));
                z.avail_in = csize;
                z.next_out = reinterpret_cast<Bytef *> (out.data ());
                z.avail_out = usize;
                int const r {inflate (&z, Z_FINISH)};
                bool const whole {Z_STREAM_END == r && z.total_out == usize};
                inflateEnd (&z);
                if (!whole) return fail ("the ZIP entry did not inflate");
              }
            else return fail ("a ZIP method other than deflate");
            if (crc != crc_of (out)) return fail ("the ZIP entry's CRC does not match");
            return out;
          }
        cd += 46 + nlen + xlen + clen;
      }
    return fail ("no such entry in the ZIP");
  }

  QStringList logs_of (QDir const& dataDir)
  {
    QStringList out;
    for (auto const& name : dataDir.entryList (QDir::Files, QDir::Name))
      if (is_log (name) && name != QLatin1String {main_log}) out << name;
    if (QFileInfo {dataDir.filePath (main_log)}.isFile ()) out.prepend (main_log);
    return out;
  }

  namespace
  {
    // a file read whole, or false with the system's word
    bool read_all (QString const& path, QByteArray * data, QString * error)
    {
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) { *error = f.errorString (); return false; }
      *data = f.readAll ();
      bool const ok {QFileDevice::NoError == f.error ()};
      if (!ok) *error = f.errorString ();
      f.close ();
      return ok;
    }

    // what a backup says of itself at its end: its entry's name, CRC-32 and length, and its place in the order of
    // making - read from the file's last bytes, where a ZIP's directory stands
    struct Said
    {
      bool ok {false};
      QByteArray name;
      quint32 crc {0}, size {0};
      qint64 place {0}, bytes {0};
    };
    Said said_by (QString const& path)
    {
      Said s;
      QFile f {path};
      if (!f.open (QIODevice::ReadOnly)) return s;
      qint64 const size {f.size ()}, base {qMax (qint64 (0), size - zip_end_bytes)};
      if (!f.seek (base)) return s;
      QByteArray const end {f.readAll ()};
      if (QFileDevice::NoError != f.error () || end.size () != size - base) return s;
      s.ok = zip_first_entry (end, &s.name, &s.crc, &s.size, base, &s.place);
      s.bytes = size;
      return s;
    }

    // a backup read whole - inflated, its CRC checked - and held against the log
    bool proved (QString const& path, QByteArray const& entry, QByteArray const& data)
    {
      QByteArray zip;
      QString why;
      return read_all (path, &zip, &why) && zip_read (zip, entry, &why) == data;
    }

    // what was written, on the disk and not in the system's memory alone. A file system that cannot do it (EINVAL,
    // ENOSYS, ENOTSUP) is not held against the backup; a disk that fails is
    bool to_disk (QFile& f)
    {
#ifdef Q_OS_WIN
      return 0 == ::_commit (f.handle ());
#else
      if (0 == ::fsync (f.handle ())) return true;
      return EINVAL == errno || ENOSYS == errno || ENOTSUP == errno;
#endif
    }

    // and the folder's own entry, the backup's new name (where a folder can be opened: not on Windows)
    void folder_to_disk (QString const& path)
    {
#ifndef Q_OS_WIN
      int const fd {::open (QFile::encodeName (path).constData (), O_RDONLY)};
      if (fd >= 0)
        {
          ::fsync (fd);
          ::close (fd);
        }
#else
      Q_UNUSED (path);
#endif
    }

    // the log as it stands, or why not (logbackup.h, "a snapshot")
    Outcome snapshot (QString const& path, Options const& options, QByteArray * data, QDateTime * modified, Why * why, QString * detail)
    {
      qint64 lastSize {-1};
      QDateTime lastTime;
      int const n {qMax (1, options.looks)};
      for (int look = 1; look <= n; ++look)
        {
          QFileInfo const before {path};
          if (!before.isFile ()) return Outcome::Nothing;
          qint64 const size0 {before.size ()};
          QDateTime const time0 {before.lastModified ()};
          if (size0 > options.maxLog) { *why = Why::LogNotRead; *detail = QString {"%1 bytes"}.arg (size0); return Outcome::Failed; }
          if (!read_all (path, data, detail)) { *why = Why::LogNotRead; return Outcome::Failed; }
          if (options.read) options.read ();
          QFileInfo const after {path};   // a fresh look: QFileInfo keeps what it saw
          bool const same {after.size () == size0 && after.lastModified () == time0 && data->size () == size0};
          bool const asBefore {same && size0 == lastSize && time0 == lastTime};
          Look const verdict {judge (same, ends_behind_record (*data), asBefore, look == n)};
          if (Look::Whole == verdict)
            {
              if (data->isEmpty ()) return Outcome::Nothing;
              *modified = time0;
              return Outcome::Made;   // a snapshot: the caller makes the backup of it
            }
          if (Look::Changing == verdict) return Outcome::Changing;
          lastSize = same ? size0 : -1;
          lastTime = time0;
          if (options.wait) options.wait (options.waitMs); else QThread::msleep (static_cast<unsigned long> (qMax (0, options.waitMs)));
        }
      return Outcome::Changing;
    }
  }

  Result back_up (QDir const& dataDir, QString const& logName, QDateTime const& now, Options const& options)
  {
    Result r;
    r.log = logName;
    if (!is_log (logName)) return r;
    QByteArray data;
    QDateTime modified;
    Outcome const seen {snapshot (dataDir.filePath (logName), options, &data, &modified, &r.why, &r.detail)};
    if (Outcome::Made != seen) { r.outcome = seen; return r; }
    r.bytes = data.size ();

    QDir const dir {dataDir.filePath (folder)};
    QStringList const names {dir.exists () ? dir.entryList (QDir::Files | QDir::NoSymLinks) : QStringList {}};
    QByteArray const entry {logName.toUtf8 ()};
    quint32 const crc {crc_of (data)};
    // each backup asked its place in the order of making - for the one made last, for the backup to be made and for
    // what goes behind it
    QList<Made> made;
    for (auto const& one : backups_of (names, logName))
      {
        Said const s {said_by (dir.filePath (one))};
        made << Made {one, s.ok ? s.place : 0};
      }
    // held by the backup made last: nothing to do. By that one alone - a log that an older backup holds is a
    // version of its own again
    QString const last {made_last (made)};
    if (!last.isEmpty ())
      {
        Said const s {said_by (dir.filePath (last))};
        if (s.ok && s.name == entry && qint64 (s.size) == qint64 (data.size ()) && s.crc == crc
            && (!options.prove || proved (dir.filePath (last), entry, data)))
          {
            r.outcome = Outcome::Unchanged;
            r.backup = last;
            r.zipBytes = s.bytes;
            return r;
          }
      }

    r.outcome = Outcome::Failed;
    QString error;
    qint64 const place {next_place (made)};
    QByteArray const zip {zip_one (entry, data, modified, place, &error)};
    if (zip.isEmpty ()) { r.why = Why::NotReadBack; r.detail = error; return r; }
    if (!dir.exists () && !dataDir.mkpath (folder)) { r.why = Why::FolderNotWritten; r.detail = dir.absolutePath (); return r; }
    QString const name {backup_name (logName, now)};
    QString const path {dir.filePath (name)}, part {path + ".part"};
    if (QFileInfo::exists (path)) { r.why = Why::FolderNotWritten; r.detail = name + " exists"; return r; }
    {
      QFile f {part};
      if (!f.open (QIODevice::WriteOnly | QIODevice::Truncate)) { r.why = Why::FolderNotWritten; r.detail = f.errorString (); return r; }
      bool const written {f.write (zip) == zip.size () && f.flush () && to_disk (f)};
      QString const said {f.errorString ()};
      f.close ();
      if (!written || QFileDevice::NoError != f.error ())
        {
          QFile::remove (part);
          r.why = Why::FolderNotWritten; r.detail = said;
          return r;
        }
    }
    // read back from the disk, whole, and held against what was read from the log
    {
      QByteArray back;
      QString said;
      if (!read_all (part, &back, &said) || back != zip || zip_read (back, entry, &said) != data)
        {
          QFile::remove (part);
          r.why = Why::NotReadBack; r.detail = said;
          return r;
        }
    }
    if (!QFile::rename (part, path))   // never onto a name that exists: QFile::rename does not replace
      {
        QFile::remove (part);
        r.why = Why::FolderNotWritten; r.detail = name;
        return r;
      }
    folder_to_disk (dir.absolutePath ());
    r.outcome = Outcome::Made;
    r.why = Why::None;
    r.backup = name;
    r.zipBytes = zip.size ();

    // and only now the older ones: this log's, by this program's names, files only, no link, nothing read-only -
    // all but those made last, the new one the last of them
    made << Made {name, place};
    for (auto const& old : to_remove (made, keep (logName)))
      {
        QFileInfo const f {dir.filePath (old)};
        if (f.isSymLink () || !f.isFile () || !f.isWritable ()) continue;
        if (QFile::remove (f.absoluteFilePath ())) r.removed << old;
      }
    // and what another start left unfinished, once it is a day old
    for (auto const& n : dir.entryList (QDir::Files | QDir::NoSymLinks))
      {
        QFileInfo const f {dir.filePath (n)};
        if (stale_part (n, logName, f.lastModified (), now) && f.isWritable () && QFile::remove (f.absoluteFilePath ())) r.removed << n;
      }
    return r;
  }

  QList<Result> run (QDir const& dataDir, QDateTime const& now, Options const& options)
  {
    QList<Result> out;
    for (auto const& log : logs_of (dataDir)) out << back_up (dataDir, log, now, options);
    return out;
  }
}
