// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAbstractItemView>

#include "registry.h"

namespace rice
{

namespace
{

// With whole rows selected, the cells of one row make one highlight: only its two ends keep the
// design's corners, so there is no gap between the columns.
Corners rowCorners(Corners c, const QStyleOptionViewItem *o, const QWidget *w)
{
    const auto *view = qobject_cast<const QAbstractItemView *>(w ? w->parentWidget() : nullptr);
    if (!view)
        view = qobject_cast<const QAbstractItemView *>(w);
    if (!view || view->selectionBehavior() != QAbstractItemView::SelectRows)
        return c;
    int square[2] = {-1, -1}; // CSS order: TL, TR, BR, BL
    switch (o->viewItemPosition) {
    case QStyleOptionViewItem::Beginning:
        square[0] = 1, square[1] = 2;
        break;
    case QStyleOptionViewItem::End:
        square[0] = 0, square[1] = 3;
        break;
    case QStyleOptionViewItem::Middle:
        square[0] = 0, square[1] = 1;
        for (int i : {2, 3}) {
            c.kind[i] = RICEDES_TR_SHARP;
            c.size[i] = 0;
        }
        break;
    default:
        return c;
    }
    for (int i : square) {
        if (i < 0)
            continue;
        c.kind[i] = RICEDES_TR_SHARP;
        c.size[i] = 0;
    }
    return c;
}

} // namespace

void installItemView(Registry &r)
{
    r.primitive(QStyle::PE_PanelItemViewRow, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionViewItem>();
        if (o && (o->features & QStyleOptionViewItem::Alternate))
            c.p->fillRect(c.rect(), c.color(QPalette::AlternateBase));
        return false; // QCommonStyle still paints selection for the row
    });
    r.primitive(QStyle::PE_PanelItemViewItem, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionViewItem>();
        if (!o)
            return false;
        if (o->features & QStyleOptionViewItem::Alternate)
            c.p->fillRect(c.rect(), c.color(QPalette::AlternateBase));
        const Corners rad = rowCorners(c.corners(RICEDES_ROW), o, c.w);
        if (o->state & QStyle::State_Selected) {
            // The profile's selected fill (flat by default) replaces the highlight; hover lifts
            // either one (profile() lifts a given fill itself).
            const QColor highlight = c.color(QPalette::Highlight);
            const QColor fill =
                c.profile({c.hover() ? c.theme.hover(highlight) : highlight, Qt::transparent},
                          c.theme.rules().emphasis.row,
                          Rules::Emphasis::Flat,
                          true,
                          c.color(QPalette::Base))
                    .fill;
            box(c.p, c.rect(), rad, fill, Qt::transparent, 0);
        } else if ((o->state & QStyle::State_HasFocus) && c.enabled()) {
            // The current row of a focused view, with no frame round its text.
            const QColor cur = c.theme.currentContainer();
            box(c.p, c.rect(), rad, c.hover() ? c.theme.hover(cur) : cur, Qt::transparent, 0);
        } else if (c.hover() && c.enabled()) {
            box(c.p, c.rect(), rad, c.theme.hover(c.color(QPalette::Base)), Qt::transparent, 0);
        }
        return true;
    });
}

} // namespace rice
