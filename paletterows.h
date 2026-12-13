// -*- Mode: C++ -*-
#ifndef PALETTEROWS_H
#define PALETTEROWS_H
/* CE3TSK 2026-12-12 (TODO.md 3.-379): the rows of the Wide Graph's palette selector keep their colours in the dark
 * style.
 *
 * A row's colour is its item's background (palettepresets.h: green for the leading row - two of them when this
 * was written -, another colour for a palette file). This program's style shows a selector's list as a MENU, and
 * Qt's own delegate for such a
 * list draws every row as a menu's item. The light style draws the item's background under it. The dark style is a
 * style sheet over the whole program, and it gives every menu item a background of its own (QMenu::item) - over
 * the row's: seen on the first picture (tools/ui-check/palettes.sh), the two leading rows in bold and on no colour
 * at all.
 *
 * So the selector's list has this delegate, which draws its rows as a LIST's rows - Qt's own way for those, which
 * draws an item's background in both styles (test/harness/test_palettepresets.cpp holds that against the program's
 * dark sheet) - and keeps their HEIGHT: a menu's item is a good deal higher than a list's row, and the list of some
 * thirty palettes would have shrunk to two thirds. Where the style shows a selector's list as a menu, a row is as
 * high as the style makes a menu's item of its text, as Qt's own delegate there reckons it.
 */
#include <QComboBox>
#include <QStyle>
#include <QStyleOptionComboBox>
#include <QStyleOptionMenuItem>
#include <QStyledItemDelegate>

class PaletteRowDelegate final
  : public QStyledItemDelegate
{
public:
  explicit PaletteRowDelegate (QComboBox * selector)
    : QStyledItemDelegate {selector}
    , selector_ {selector}
  {
  }

  QSize sizeHint (QStyleOptionViewItem const& option, QModelIndex const& index) const override
  {
    QSize size {QStyledItemDelegate::sizeHint (option, index)};
    if (!selector_) return size;
    // the style is asked as the selector asks it: of a selector that is not editable (a style may say "a menu" of
    // those alone)
    QStyleOptionComboBox box;
    box.initFrom (selector_);
    box.editable = selector_->isEditable ();
    if (selector_->style ()->styleHint (QStyle::SH_ComboBox_Popup, &box, selector_))
      {
        // a menu's item of this row's text, as QComboMenuDelegate describes it to the style
        QStyleOptionMenuItem item;
        item.menuItemType = QStyleOptionMenuItem::Normal;
        item.checkType = QStyleOptionMenuItem::NonExclusive;
        item.text = index.data (Qt::DisplayRole).toString ();
        item.font = option.font;
        item.fontMetrics = option.fontMetrics;
        item.maxIconWidth = option.decorationSize.width () + 4;
        item.rect = item.menuRect = option.rect;
        size.setHeight (qMax (size.height ()
                              , selector_->style ()->sizeFromContents (QStyle::CT_MenuItem, &item, option.rect.size (), selector_).height ()));
      }
    return size;
  }

private:
  QComboBox * selector_;
};

#endif
