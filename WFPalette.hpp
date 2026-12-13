#ifndef W_F_PALETTE_HPP__
#define W_F_PALETTE_HPP__

#include <functional>

#include <QMetaType>
#include <QList>
#include <QVector>
#include <QColor>
#include <QString>

class QWidget;

//
// Class WFPalette
//
//	Encapulates  a waterfall palette  description.  A  colour gradient
//	over 256 intervals is described  by a list of RGB colour triplets.
//	The list of  colours are use to interpolate  the full 256 interval
//	waterfall colour gradient.
//
// Responsibilities
//
//	Construction from  a string which is  a path to  a file containing
//	colour  descriptions  in  the   form  rrr;ggg;bbb  on  up  to  256
//	consecutive lines, where rrr, ggg and, bbb are integral numbers in
//	the range 0<=n<256.
//
//	Construction from a list of QColor instances.  Up to the first 256
//	list elements are used.
//
//	Includes a design GUI to create or adjust a WFPalette.
//
class WFPalette
{
public:
  using Colours = QList<QColor>;

  WFPalette () = default;
  explicit WFPalette (Colours const&);
  explicit WFPalette (QString const& file_path);
  WFPalette (WFPalette const&) = default;
  WFPalette& operator = (WFPalette const&) = default;

  Colours colours () const {return colours_;}

  // interpolate a gradient over 256 steps
  QVector<QColor> interpolate () const;

  // CE3TSK 2026-12-12: what the design GUI is told, and what it tells back (palettepresets.h has the rules)
  struct Design
  {
    QString documents;          // Export... starts there every time, Import... the first time; empty: the Documents folder
    QString import_directory;   // where Import... starts; empty: documents. Set as soon as a file is chosen.
    // how a failed import or export is said - the program's own message box; none given: Qt's
    std::function<void (QWidget * parent, QString const& title, QString const& text)> failed;
  };

  // returns true if colours have been modified
  bool design (Design * context = nullptr);

private:
  Colours colours_;
};

Q_DECLARE_METATYPE (WFPalette::Colours);

#endif
