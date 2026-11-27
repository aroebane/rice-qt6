// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QTabBar>

#include "registry.h"

namespace rice
{

namespace
{

bool horizontal(QTabBar::Shape s)
{
    return s == QTabBar::RoundedNorth || s == QTabBar::RoundedSouth ||
           s == QTabBar::TriangularNorth || s == QTabBar::TriangularSouth;
}

// The side of a tab that faces the page: its two corners there stay square, so it never rounds
// into the page frame. Corners are in CSS order: top-left, top-right, bottom-right, bottom-left.
Corners joinedToPage(Corners c, QTabBar::Shape s)
{
    int a = 0, b = 0;
    switch (s) {
    case QTabBar::RoundedNorth:
    case QTabBar::TriangularNorth:
        a = 2, b = 3;
        break;
    case QTabBar::RoundedSouth:
    case QTabBar::TriangularSouth:
        a = 0, b = 1;
        break;
    case QTabBar::RoundedWest:
    case QTabBar::TriangularWest:
        a = 1, b = 2;
        break;
    case QTabBar::RoundedEast:
    case QTabBar::TriangularEast:
        a = 0, b = 3;
        break;
    }
    for (int i : {a, b}) {
        c.kind[i] = RICEDES_TR_SHARP;
        c.size[i] = 0;
    }
    return c;
}

} // namespace

void installTab(Registry &r)
{
    // Selected tab: the tonal container, nothing else. State is fill and text, as in the shell.
    r.control(QStyle::CE_TabBarTabShape, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionTab>();
        if (!o)
            return false;
        const bool selected = o->state & QStyle::State_Selected;
        const Rules::Emphasis family = c.theme.rules().emphasis.tab;
        const QColor rest = c.restFill(Qt::transparent, family);
        QColor fill = rest;
        if (selected && !c.enabled())
            fill = c.theme.disabledFill(); // keeps marking the current tab
        else if (selected || (c.enabled() && (c.hover() || c.sunken())))
            fill = c.surfaceFill(rest.alpha() ? rest : c.color(QPalette::Window), selected);
        const Corners cr = joinedToPage(c.corners(RICEDES_TAB), o->shape);
        // A tab rests without a boundary unless an element or [Emphasis] asks for one.
        const QColor edge = c.restBorder(Qt::transparent, family, Rules::Emphasis::Flat);
        const auto look = c.profile({fill, c.boundary(edge)},
                                    family,
                                    Rules::Emphasis::Flat,
                                    selected,
                                    c.color(QPalette::Window));
        box(c.p, o->rect, cr, look.fill, look.border, look.border.alpha() ? c.borderWidth() : 0);
        return true;
    });
    // Label: icon and text, centred, in the container's text color when selected.
    r.control(QStyle::CE_TabBarTabLabel, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionTab>();
        if (!o || !horizontal(o->shape))
            return false; // vertical tabs keep the stock label
        const Rules::Shape &s = c.theme.rules().shape;
        const bool selected = o->state & QStyle::State_Selected;
        const QColor given = selected ? c.selectText(c.theme.rules().emphasis.tab,
                                                     Rules::Emphasis::Flat,
                                                     c.color(QPalette::Window))
                                      : QColor();
        const QColor ink = selected ? (given.isValid() ? given : c.theme.containerText())
                                    : c.theme.role("tabText", c.color(QPalette::WindowText));
        QRect rc = o->rect.adjusted(s.padding, 0, -s.padding, 0);
        // Leave room for the close button the tab bar placed on the side.
        if (!o->leftButtonSize.isEmpty())
            rc.setLeft(rc.left() + o->leftButtonSize.width() + s.spacing);
        if (!o->rightButtonSize.isEmpty())
            rc.setRight(rc.right() - o->rightButtonSize.width() - s.spacing);
        QPalette pal = o->palette;
        pal.setColor(QPalette::WindowText, ink);
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        QRect text = rc;
        if (!o->icon.isNull()) {
            const QSize isz =
                o->iconSize.isValid() ? o->iconSize : QSize(s.indicatorSize, s.indicatorSize);
            const QIcon::Mode mode =
                c.enabled() ? (selected ? QIcon::Selected : QIcon::Normal) : QIcon::Disabled;
            const QColor ink =
                selected ? o->palette.color(QPalette::HighlightedText)
                         : c.theme.role("tabText", o->palette.color(QPalette::WindowText));
            const QPixmap px = tinted(o->icon.pixmap(isz, mode, selected ? QIcon::On : QIcon::Off),
                                      c.enabled() ? ink : c.theme.disabledText(ink));
            const int w = static_cast<int>(px.width() / px.devicePixelRatio());
            const int textW = o->fontMetrics.horizontalAdvance(o->text);
            const int total = w + (o->text.isEmpty() ? 0 : s.spacing + textW);
            const int x = qMax(rc.left(), rc.center().x() - total / 2);
            c.p->drawPixmap(
                QPoint(x, rc.center().y() - px.height() / int(2 * px.devicePixelRatio()) + 1), px);
            text.setLeft(x + w + s.spacing);
        }
        const int align = static_cast<int>(Qt::AlignVCenter |
                                           (o->icon.isNull() ? Qt::AlignHCenter : Qt::AlignLeft));
        st->drawItemText(c.p,
                         text,
                         align | Qt::TextShowMnemonic,
                         pal,
                         c.enabled(),
                         o->fontMetrics.elidedText(o->text, Qt::ElideRight, text.width()),
                         QPalette::WindowText);
        if (c.focus()) {
            QStyleOptionFocusRect ring;
            ring.QStyleOption::operator=(*o);
            ring.rect = o->rect;
            ring.backgroundColor = o->palette.color(QPalette::Window);
            st->drawPrimitive(QStyle::PE_FrameFocusRect, &ring, c.p, c.w);
        }
        return true;
    });
    r.primitive(QStyle::PE_FrameTabBarBase, [](const PaintContext &) { return true; });
    r.size(QStyle::CT_TabBarTab, [](const Theme &t, const QStyleOption *, const QSize &content) {
        const Rules::Shape &s = t.rules().shape;
        return QSize(content.width() + 2 * s.padding,
                     qMax(content.height() + s.padding, s.controlHeight));
    });
    r.metric(QStyle::PM_TabBarTabHSpace,
             [](const Theme &t) { return 2 * t.rules().shape.padding; });
    r.metric(QStyle::PM_TabBarTabVSpace, [](const Theme &t) { return t.rules().shape.padding; });
    r.metric(QStyle::PM_TabBarTabShiftHorizontal, [](const Theme &) { return 0; });
    r.metric(QStyle::PM_TabBarTabShiftVertical, [](const Theme &) { return 0; });
    r.metric(QStyle::PM_TabBarBaseOverlap, [](const Theme &) { return 0; });
}

} // namespace rice
