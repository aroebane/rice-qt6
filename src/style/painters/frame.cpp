// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAbstractScrollArea>

#include "registry.h"

namespace rice
{

void installFrame(Registry &r)
{
    const auto outline = [](const PaintContext &c) {
        // A scroll area's frame is filled with the view colour, so the ring between its
        // rounded outline and the square viewport is not left as window colour.
        const bool view = qobject_cast<const QAbstractScrollArea *>(c.w) && c.enabled();
        box(c.p,
            c.rect(),
            c.corners(RICEDES_FRAME),
            c.restFill(view ? c.color(QPalette::Base) : QColor(Qt::transparent)),
            c.restBorder(c.theme.role("borderSubtle", c.theme.border())),
            c.borderWidth());
        return true;
    };
    r.primitive(QStyle::PE_Frame, outline);
    // A group box frame is a divider, not a control at rest: it shows even where controls rest
    // without a border, or the group would lose its edge.
    r.primitive(QStyle::PE_FrameGroupBox, [](const PaintContext &c) {
        box(c.p,
            c.rect(),
            c.corners(RICEDES_FRAME),
            c.restFill(QColor(Qt::transparent)),
            c.el && c.el->border.isValid() ? c.el->border : c.theme.divider(),
            c.borderWidth());
        return true;
    });
    // The page frame is drawn whole. A corner the tab bar starts or ends on is square, so the
    // frame does not round away beneath the first or last tab.
    r.primitive(QStyle::PE_FrameTabWidget, [](const PaintContext &c) {
        Corners cr = c.corners(RICEDES_FRAME);
        if (const auto *o = c.as<QStyleOptionTabWidgetFrame>()) {
            const QRect f = o->rect, t = o->tabBarRect;
            const auto square = [&cr](int i) {
                cr.kind[i] = RICEDES_TR_SHARP;
                cr.size[i] = 0;
            };
            switch (o->shape) {
            case QTabBar::RoundedNorth:
            case QTabBar::TriangularNorth:
                if (t.left() <= f.left() + 1)
                    square(0);
                if (t.right() >= f.right() - 1)
                    square(1);
                break;
            case QTabBar::RoundedSouth:
            case QTabBar::TriangularSouth:
                if (t.left() <= f.left() + 1)
                    square(3);
                if (t.right() >= f.right() - 1)
                    square(2);
                break;
            case QTabBar::RoundedWest:
            case QTabBar::TriangularWest:
                if (t.top() <= f.top() + 1)
                    square(0);
                if (t.bottom() >= f.bottom() - 1)
                    square(3);
                break;
            case QTabBar::RoundedEast:
            case QTabBar::TriangularEast:
                if (t.top() <= f.top() + 1)
                    square(1);
                if (t.bottom() >= f.bottom() - 1)
                    square(2);
                break;
            }
        }
        box(c.p,
            c.rect(),
            cr,
            c.restFill(Qt::transparent),
            c.restBorder(c.theme.role("borderSubtle", c.theme.border())),
            c.borderWidth());
        return true;
    });
    // Header cell: flat window fill, a line underneath, a wash on hover. The sort
    // arrow and label are drawn by their own elements.
    r.control(QStyle::CE_HeaderSection, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        const QRect rc = c.rect();
        const Rules::Emphasis family = c.theme.rules().emphasis.button;
        const QColor window = c.color(QPalette::Window);
        const QColor fill = c.profile({c.surfaceFill(c.restFill(window, family)), Qt::transparent},
                                      family,
                                      Rules::Emphasis::Flat,
                                      false,
                                      window)
                                .fill;
        c.p->fillRect(rc, fill);
        c.p->fillRect(QRect(rc.left(), rc.bottom() - s.borderWidth + 1, rc.width(), s.borderWidth),
                      c.el && c.el->border.isValid()
                          ? c.el->border
                          : c.theme.role("borderRule", c.theme.border()));
        return true;
    });
    // Splitter handle and dock resize handle: invisible until pointed at.
    const auto handle = [](const PaintContext &c) {
        if (c.enabled() && (c.hover() || c.sunken()))
            c.p->fillRect(c.rect(),
                          c.sunken() ? c.theme.pressed(c.color(QPalette::Window))
                                     : c.theme.hover(c.color(QPalette::Window)));
        return true;
    };
    r.control(QStyle::CE_Splitter, handle);
    r.primitive(QStyle::PE_IndicatorDockWidgetResizeHandle, handle);
    r.metric(QStyle::PM_SplitterWidth,
             [](const Theme &t) { return qMax(4, t.rules().shape.spacing); });
    r.metric(QStyle::PM_DefaultFrameWidth,
             [](const Theme &t) { return t.rules().shape.borderWidth; });
}

} // namespace rice
