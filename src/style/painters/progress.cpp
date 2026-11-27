// SPDX-License-Identifier: GPL-3.0-or-later
#include "registry.h"

namespace rice
{

// A bar is as thick as half an indicator, centred in whatever box the layout gave it, so a
// stretched progress bar stays a bar and not a block.
static QRect thin(const Theme &t, const QRect &r, bool horizontal)
{
    const int thick = qMax(4, t.rules().shape.indicatorSize / 2);
    QRect out = r;
    if (horizontal && r.height() > thick)
        out = QRect(r.left(), r.center().y() - thick / 2, r.width(), thick);
    else if (!horizontal && r.width() > thick)
        out = QRect(r.center().x() - thick / 2, r.top(), thick, r.height());
    return out;
}

void installProgress(Registry &r)
{
    r.control(QStyle::CE_ProgressBarGroove, [](const PaintContext &c) {
        box(c.p,
            thin(c.theme, c.rect(), c.opt->state & QStyle::State_Horizontal),
            c.corners(RICEDES_PROGRESS),
            c.theme.role("track", c.theme.hover(c.color(QPalette::Button))),
            Qt::transparent,
            0);
        return true;
    });
    r.control(QStyle::CE_ProgressBarContents, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionProgressBar>();
        if (!o)
            return false;
        const bool vertical = o->state & QStyle::State_Horizontal ? false : true;
        const qint64 range = qint64(o->maximum) - o->minimum;
        const double frac = range > 0 ? double(o->progress - o->minimum) / double(range)
                                      : 0.3; // busy: fixed segment
        QRectF bar(thin(c.theme, o->rect, !vertical));
        if (vertical)
            bar.setTop(bar.bottom() - bar.height() * frac);
        else if (o->invertedAppearance)
            bar.setLeft(bar.right() - bar.width() * frac);
        else
            bar.setWidth(bar.width() * frac);
        if (bar.width() > 0 && bar.height() > 0)
            box(c.p,
                bar,
                c.corners(RICEDES_PROGRESS),
                c.enabled() ? c.theme.primary() : c.theme.disabledStrong(c.theme.primary()),
                Qt::transparent,
                0);
        return true;
    });
    r.metric(QStyle::PM_ProgressBarChunkWidth, [](const Theme &) { return 1; });
}

} // namespace rice
