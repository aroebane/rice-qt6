// SPDX-License-Identifier: GPL-3.0-or-later
#include "registry.h"

namespace rice
{

void installToolbar(Registry &r)
{
    r.primitive(QStyle::PE_PanelButtonTool, [](const PaintContext &c) {
        const Rules::Emphasis family = c.theme.rules().emphasis.button;
        const QColor window = c.color(QPalette::Window);
        const QColor rest = c.restFill(Qt::transparent, family);
        const QColor edge = c.restBorder(Qt::transparent, family, Rules::Emphasis::Flat);
        const bool resting = rest.alpha() || edge.alpha();
        // Flat until touched, unless the emphasis or the element gives it a resting look.
        if (!resting && !(c.enabled() && (c.hover() || c.sunken() || c.on() || c.focus())))
            return true;
        const QColor fill = c.surfaceFill(rest.alpha() ? rest : window, c.on());
        const auto look =
            c.profile({fill, c.boundary(edge)}, family, Rules::Emphasis::Flat, c.on(), window);
        box(c.p,
            c.rect(),
            c.corners(RICEDES_BUTTON),
            look.fill,
            look.border,
            look.border.alpha() ? c.borderWidth() : 0);
        return true;
    });
    r.primitive(QStyle::PE_IndicatorToolBarSeparator, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        const QRect rc = c.rect();
        if (rc.width() > rc.height())
            c.p->fillRect(QRect(rc.left() + s.padding,
                                rc.center().y(),
                                rc.width() - 2 * s.padding,
                                s.borderWidth),
                          c.theme.role("borderRule", c.theme.border()));
        else
            c.p->fillRect(QRect(rc.center().x(),
                                rc.top() + s.padding,
                                s.borderWidth,
                                rc.height() - 2 * s.padding),
                          c.theme.role("borderRule", c.theme.border()));
        return true;
    });
    r.primitive(QStyle::PE_PanelTipLabel, [](const PaintContext &c) {
        box(c.p,
            c.rect(),
            c.corners(RICEDES_TOOLTIP),
            c.restFill(c.color(QPalette::ToolTipBase)),
            c.floatEdge(),
            c.borderWidth());
        return true;
    });
    r.primitive(QStyle::PE_FrameStatusBarItem, [](const PaintContext &) { return true; });
}

} // namespace rice
