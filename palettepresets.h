// -*- Mode: C++ -*-
#ifndef PALETTEPRESETS_H
#define PALETTEPRESETS_H
/* CE3TSK 2026-12-12 (the operator's idea, TODO.md 3.-379): the Wide Graph's palette selector, and the palette
 * dialog's folders - the rules alone, so that they can be tested without a window
 * (test/harness/test_palettepresets.cpp); widegraph.cpp and WFPalette.cpp do what they say.
 *
 * The selector lists
 *   "Default" and "Alternative"   first, in that order, on green and in bold: the palette the program starts with,
 *                                 and a second one kept inside it - YO2MAX's, which mimics the waterfall of a
 *                                 FlexRadio Maestro (Palettes/Alternative.pal);
 *   the other palettes            kept inside the program, as they were listed before;
 *   the palette files             every *.pal of the Documents folder that reads as a palette, on another colour -
 *                                 where the palette dialog's Export... starts every time, so that what the
 *                                 operator has exported is chosen here without an Import;
 *   "User Defined"                last, as before: the palette the dialog was closed with.
 *
 * A palette file is WSJT-X's: one colour a line, "red;green;blue", each 0 to 255, up to 256 lines - written and read
 * alike by WSJT-X, so the files go both ways.
 */
#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QStringList>

namespace palette_presets
{
  // what a row of the selector is: kept inside the program, a file of the Documents folder, the user's own
  enum Kind {BuiltIn, File, User};

  // the two that lead the list
  inline bool leads (QString const& name) { return name == "Default" || name == "Alternative"; }

  // the palettes kept inside the program, in the selector's order: "Default", "Alternative", then the others as
  // they come
  inline QStringList ordered (QStringList names)
  {
    QStringList first;
    for (auto const * name : {"Default", "Alternative"}) if (names.removeAll (name)) first << name;
    return first + names;
  }

  /* the palette files of a folder - its top level, no folder under it: their names, small and capital letters
     alike. A palette is at most 256 short lines: a file of more than 16 KiB is something else's ".pal" and is
     passed over without being read. No folder named: none. (Whether a file READS as a palette is the caller's to
     try - it has the reader.) */
  inline QStringList files (QString const& folder)
  {
    QStringList names;
    if (folder.isEmpty ()) return names;
    QDir const dir {folder};
    for (auto const& file : dir.entryInfoList (QStringList {} << "*.pal", QDir::Files, QDir::Name | QDir::IgnoreCase))
      if (file.size () <= 16384) names << file.fileName ();
    return names;
  }

  /* a file's entry in the list: its name without ".pal" - or WITH it when the name alone is taken already, by a
     palette kept inside the program, by "User Defined", or by a file listed before it. No two entries read alike;
     the selector knows an entry by its kind and its name, never by its text. */
  inline QString entry (QString const& fileName, QStringList const& taken)
  {
    QString const name {QFileInfo {fileName}.completeBaseName ()};
    for (auto const& word : taken) if (!name.compare (word, Qt::CaseInsensitive)) return fileName;
    return name;
  }

  /* the file an export is written to: ".pal" is put behind a name that does not end so - unless that very file is
     there already, which the operator then chose to overwrite as it is. (The rule was "a path with no dot in it":
     with a dot anywhere in the folders' names - a user called first.last - a name typed without ".pal" got none,
     and would never be listed.) */
  inline QString exportName (QString const& chosen, bool exists)
  {
    return chosen.endsWith (".pal", Qt::CaseInsensitive) || exists ? chosen : chosen + ".pal";
  }

  // where Import... starts: the folder remembered, while it is still there - else the Documents folder
  inline QString importStart (QString const& remembered, QString const& documents)
  {
    return !remembered.isEmpty () && QDir {remembered}.exists () ? remembered : documents;
  }

  // what is remembered when a file was chosen to import: its folder - nothing when that is the Documents folder,
  // so that a profile which never left it keeps following it
  inline QString importRemember (QString const& chosenFile, QString const& documents)
  {
    QString const folder {QFileInfo {chosenFile}.absolutePath ()};
    return !documents.isEmpty () && QDir {folder} == QDir {documents} ? QString {} : folder;
  }
}

#endif
