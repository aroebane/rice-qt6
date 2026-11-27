// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>

#include "registry.h"

namespace rice
{

namespace
{

// The menu keeps one column for the marks (icon or check) of all its items, so the labels of the
// items without one stand on the same line as those with one.
bool hasMarkColumn(const QStyleOptionMenuItem *m)
{
    return m->checkType != QStyleOptionMenuItem::NotCheckable || !m->icon.isNull() ||
           m->maxIconWidth > 0 || m->menuHasCheckableItems;
}

} // namespace

void installMenu(Registry &r)
{
    r.primitive(QStyle::PE_PanelMenu, [](const PaintContext &c) {
        box(c.p,
            c.rect(),
            c.corners(RICEDES_MENU),
            c.restFill(c.theme.paintColor(QStringLiteral("@elevated"))),
            c.floatEdge(),
            c.borderWidth());
        return true;
    });
    r.primitive(QStyle::PE_FrameMenu, [](const PaintContext &) { return true; });
    r.control(QStyle::CE_MenuEmptyArea, [](const PaintContext &) { return true; });
    r.control(QStyle::CE_MenuItem, [](const PaintContext &c) {
        const auto *m = c.as<QStyleOptionMenuItem>();
        if (!m)
            return false;
        const Rules::Shape &s = c.theme.rules().shape;
        QPainter *p = c.p;
        const QRect cell = m->rect.adjusted(s.spacing / 2, 0, -s.spacing / 2, 0);
        if (m->menuItemType == QStyleOptionMenuItem::Separator) {
            p->fillRect(QRect(cell.left() + s.padding,
                              cell.center().y(),
                              cell.width() - 2 * s.padding,
                              s.borderWidth),
                        c.theme.role("borderRule", c.theme.border()));
            return true;
        }
        // The item under the pointer or the keyboard is the current one: the hover wash, which
        // the profile's select slots (fill, border, text) replace where the producer sets them.
        const bool lit = c.enabled() && (m->state & QStyle::State_Selected);
        const Rules::Emphasis family = c.theme.rules().emphasis.menuItem;
        // What the popup is filled with (PE_PanelMenu), which the lit item is washed over.
        const QColor window = c.theme.paintColor(QStringLiteral("@elevated"));
        QColor base = m->palette.color(QPalette::Text);
        if (lit) {
            const auto look = c.profile({c.theme.hover(window), Qt::transparent},
                                        family,
                                        Rules::Emphasis::Flat,
                                        true,
                                        window);
            box(p,
                cell,
                c.corners(RICEDES_ROW),
                look.fill,
                look.border,
                look.border.alpha() ? c.borderWidth() : 0);
            const QColor given = c.selectText(family, Rules::Emphasis::Flat, window);
            if (given.isValid())
                base = given;
        }
        const QColor ink = c.enabled() ? base : c.theme.disabledText(base);
        QPalette pal = m->palette;
        pal.setColor(QPalette::Text, ink);
        pal.setColor(QPalette::WindowText, ink);
        pal.setColor(QPalette::ButtonText, ink);
        const int mark = s.indicatorSize;
        int x = cell.left() + s.padding;
        if (hasMarkColumn(m)) {
            const QRect slot(x, cell.center().y() - mark / 2, mark, mark);
            if (!m->icon.isNull()) {
                const QIcon::Mode mode =
                    c.enabled() ? (lit ? QIcon::Active : QIcon::Normal) : QIcon::Disabled;
                const QColor ink = m->palette.color(QPalette::WindowText);
                p->drawPixmap(
                    slot,
                    tinted(m->icon.pixmap(slot.size(), mode, m->checked ? QIcon::On : QIcon::Off),
                           c.enabled() ? ink : c.theme.disabledText(ink)));
            } else if (m->checked) {
                QStyleOptionButton b;
                b.rect = slot;
                b.state = QStyle::State_Enabled | QStyle::State_On;
                b.palette = m->palette;
                QStyle *st = c.w ? c.w->style() : QApplication::style();
                st->drawPrimitive(m->checkType == QStyleOptionMenuItem::Exclusive
                                      ? QStyle::PE_IndicatorRadioButton
                                      : QStyle::PE_IndicatorCheckBox,
                                  &b,
                                  p,
                                  c.w);
            }
            x += mark + s.spacing;
        }
        const int right = cell.right() - s.padding;
        const int arrow =
            m->menuItemType == QStyleOptionMenuItem::SubMenu ? mark / 2 + s.spacing : 0;
        const QString text = m->text;
        const int tab = static_cast<int>(text.indexOf(QLatin1Char('\t')));
        const int flags =
            Qt::AlignVCenter | Qt::TextShowMnemonic | Qt::TextDontClip | Qt::TextSingleLine;
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        p->save();
        p->setFont(m->font);
        st->drawItemText(p,
                         QRect(x, cell.top(), right - x - arrow, cell.height()),
                         flags | Qt::AlignLeft,
                         pal,
                         c.enabled(),
                         tab < 0 ? text : text.left(tab),
                         QPalette::Text);
        if (tab >= 0)
            st->drawItemText(p,
                             QRect(x, cell.top(), right - x - arrow, cell.height()),
                             flags | Qt::AlignRight,
                             pal,
                             c.enabled(),
                             text.mid(tab + 1),
                             QPalette::Text);
        p->restore();
        if (arrow) {
            QStyleOption a;
            a.rect = QRect(right - mark / 2, cell.center().y() - mark / 4, mark / 2, mark / 2);
            a.palette = pal;
            a.state = c.opt->state;
            st->drawPrimitive(QStyle::PE_IndicatorArrowRight, &a, p, c.w);
        }
        return true;
    });
    // Scrolling arrows at the ends of a tall menu, and the tear-off line.
    r.control(QStyle::CE_MenuScroller, [](const PaintContext &c) {
        c.p->fillRect(c.rect(), c.theme.paintColor(QStringLiteral("@elevated")));
        QStyleOption a = *c.opt;
        const int sz = c.theme.rules().shape.indicatorSize / 2;
        a.rect = QRect(0, 0, sz, sz);
        a.rect.moveCenter(c.rect().center());
        a.state &= ~QStyle::State_MouseOver;
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        st->drawPrimitive((c.opt->state & QStyle::State_DownArrow) ? QStyle::PE_IndicatorArrowDown
                                                                   : QStyle::PE_IndicatorArrowUp,
                          &a,
                          c.p,
                          c.w);
        return true;
    });
    r.control(QStyle::CE_MenuTearoff, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        const QRect rc = c.rect();
        c.p->fillRect(
            QRect(
                rc.left() + s.padding, rc.center().y(), rc.width() - 2 * s.padding, s.borderWidth),
            c.theme.role("borderRule", c.theme.border()));
        return true;
    });
    r.size(QStyle::CT_MenuItem, [](const Theme &t, const QStyleOption *o, const QSize &) {
        const auto *m = qstyleoption_cast<const QStyleOptionMenuItem *>(o);
        if (!m)
            return QSize();
        const Rules::Shape &s = t.rules().shape;
        if (m->menuItemType == QStyleOptionMenuItem::Separator)
            return QSize(10, s.borderWidth + s.spacing);
        const int tab = static_cast<int>(m->text.indexOf(QLatin1Char('\t')));
        const int textW = m->fontMetrics.horizontalAdvance(tab < 0 ? m->text : m->text.left(tab));
        const int hint =
            tab < 0 ? 0 : m->fontMetrics.horizontalAdvance(m->text.mid(tab + 1)) + 3 * s.spacing;
        const int mark = hasMarkColumn(m) ? s.indicatorSize + s.spacing : 0;
        const int arrow =
            m->menuItemType == QStyleOptionMenuItem::SubMenu ? s.indicatorSize / 2 + s.spacing : 0;
        // A row is at least the design's control height tall, as in the Quick menu item.
        return QSize(2 * s.padding + s.spacing + mark + textW + hint + arrow,
                     qMax(s.controlHeight,
                          qMax(m->fontMetrics.height() + s.padding, s.indicatorSize + s.padding)));
    });
    r.metric(QStyle::PM_MenuHMargin, [](const Theme &t) {
        return t.rules().shape.spacing / 2 + t.rules().shape.borderWidth;
    });
    r.metric(QStyle::PM_MenuVMargin, [](const Theme &t) {
        return t.rules().shape.spacing / 2 + t.rules().shape.borderWidth;
    });
    r.metric(QStyle::PM_MenuPanelWidth, [](const Theme &t) { return t.rules().shape.borderWidth; });
}

} // namespace rice
