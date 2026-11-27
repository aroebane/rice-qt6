// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>

#include "registry.h"

namespace rice
{

void installMenuBar(Registry &r)
{
    r.control(QStyle::CE_MenuBarEmptyArea, [](const PaintContext &c) {
        c.p->fillRect(c.rect(), c.color(QPalette::Window));
        return true;
    });
    // An entry is flat until it is hovered or reached by keyboard (the hover wash); while its
    // menu is open it is the container, as any selected control is.
    r.control(QStyle::CE_MenuBarItem, [](const PaintContext &c) {
        const auto *m = c.as<QStyleOptionMenuItem>();
        if (!m)
            return false;
        const bool open = c.enabled() && (m->state & QStyle::State_Sunken);
        const bool reached = c.enabled() && (m->state & QStyle::State_Selected);
        const QColor window = c.color(QPalette::Window);
        const Rules::Emphasis family = c.theme.rules().emphasis.menuItem;
        const Rules::Emphasis e = c.effective(family, Rules::Emphasis::Flat);
        c.p->fillRect(m->rect, window);
        if (open || reached) {
            QColor fill = open ? c.theme.slot(e, Rules::SelectFill, window) : QColor();
            if (!fill.isValid())
                fill = open ? m->palette.color(QPalette::Highlight) : c.theme.hover(window);
            const QColor edge =
                c.theme.slot(e, open ? Rules::SelectBorder : Rules::HoverBorder, window);
            const bool edged = edge.isValid() && edge.alpha();
            box(c.p,
                m->rect,
                c.corners(RICEDES_ROW),
                fill,
                edged ? edge : QColor(Qt::transparent),
                edged ? c.borderWidth() : 0);
        }
        const QColor given = open ? c.selectText(family, Rules::Emphasis::Flat, window) : QColor();
        const QColor base =
            open ? (given.isValid() ? given : m->palette.color(QPalette::HighlightedText))
                 : m->palette.color(QPalette::WindowText);
        QPalette pal = m->palette;
        pal.setColor(QPalette::WindowText, base);
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        int flags = Qt::AlignCenter | Qt::TextSingleLine | Qt::TextDontClip;
        if (st->styleHint(QStyle::SH_UnderlineShortcut, m, c.w))
            flags |= Qt::TextShowMnemonic;
        else
            flags |= Qt::TextHideMnemonic;
        st->drawItemText(c.p, m->rect, flags, pal, c.enabled(), m->text, QPalette::WindowText);
        return true;
    });
    r.size(QStyle::CT_MenuBarItem, [](const Theme &t, const QStyleOption *, const QSize &content) {
        const Rules::Shape &s = t.rules().shape;
        return QSize(content.width() + 2 * s.padding,
                     qMax(content.height() + s.padding, s.controlHeight));
    });
    r.metric(QStyle::PM_MenuBarPanelWidth, [](const Theme &) { return 0; });
    r.metric(QStyle::PM_MenuBarItemSpacing, [](const Theme &) { return 0; });
    r.metric(QStyle::PM_MenuBarHMargin, [](const Theme &) { return 0; });
    r.metric(QStyle::PM_MenuBarVMargin, [](const Theme &) { return 0; });
}

} // namespace rice
