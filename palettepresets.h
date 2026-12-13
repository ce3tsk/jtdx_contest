// -*- Mode: C++ -*-
#ifndef PALETTEPRESETS_H
#define PALETTEPRESETS_H
/* CE3TSK 2026-12-12 (the operator's idea, TODO.md 3.-379): the Wide Graph's palette selector, and the palette
 * dialog's folders - the rules alone, so that they can be tested without a window
 * (test/harness/test_palettepresets.cpp); widegraph.cpp and WFPalette.cpp do what they say.
 *
 * The selector lists
 *   "Default"                     first, on green: the palette the program starts with;
 *   the other palettes            kept inside the program, by name as they were listed before - among them
 *                                 "YO2MAX", YO2MAX's palette, which mimics the waterfall of a FlexRadio Maestro
 *                                 (Palettes/YO2MAX.pal). It was "Alternative", second in the list and on green,
 *                                 in one deployed build and one public commit (2026-12-12, TODO.md 3.-379); the
 *                                 operator the same evening: its own name, its place by name, no colour;
 *   the palette files             every *.pal of the Documents folder that reads as a palette, on another colour -
 *                                 where the palette dialog's Export... starts every time, so that what the
 *                                 operator has exported is chosen here without an Import;
 *   "User Defined"                last, as before: the palette the dialog was closed with.
 * The row of the palette in use - whichever of these it is - is in bold, and no other (the operator, 2026-12-13;
 * "Default" was bold whatever was in use until then).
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

  // the one that leads the list
  inline bool leads (QString const& name) { return name == "Default"; }

  // the palettes kept inside the program, in the selector's order: "Default", then the others as they come
  inline QStringList ordered (QStringList names)
  {
    QStringList first;
    if (names.removeAll ("Default")) first << "Default";
    return first + names;
  }

  /* a palette's name as the settings hold it, in today's words: YO2MAX's palette was "Alternative" where it was
     first built in (TODO.md 3.-379) - a profile that chose it then has the same palette under its name of today.
     Every other name is its own; one that no palette has is the selector's to deal with ("Default"). The choice
     is kept by NAME, never by its place in the list: a palette that moves in the list - "Default" to its head -
     is found where it stands. */
  inline QString stored (QString const& name) { return name == "Alternative" ? QStringLiteral ("YO2MAX") : name; }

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
