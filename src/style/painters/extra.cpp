// SPDX-License-Identifier: GPL-3.0-or-later
// Dial, dock title, tool box tab, size grip and rubber band.
#include <QApplication>
#include <QtMath>

#include "registry.h"

namespace rice
{

void installExtra(Registry &r)
{
    // Dial: a groove ring, the value arc in the primary color, a dot for the handle.
    r.complex(QStyle::CC_Dial, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionSlider>();
        if (!o || o->maximum <= o->minimum)
            return false;
        const Rules::Shape &s = c.theme.rules().shape;
        const qreal thick = qMax(3, s.indicatorSize / 4);
        const QRectF area = QRectF(o->rect).adjusted(thick, thick, -thick, -thick);
        const qreal d = qMin(area.width(), area.height());
        const QRectF ring(area.center().x() - d / 2, area.center().y() - d / 2, d, d);
        const bool wrap = o->dialWrapping;
        const qreal start = wrap ? 90 : 225, sweep = wrap ? 360 : 270;
        const qreal t = qreal(o->sliderPosition - o->minimum) / (o->maximum - o->minimum);
        const QColor accent =
            c.enabled() ? c.theme.primary() : c.theme.disabledStrong(c.theme.primary());
        c.p->save();
        c.p->setRenderHint(QPainter::Antialiasing);
        c.p->setBrush(Qt::NoBrush);
        QPen groove(c.theme.border(), thick, Qt::SolidLine, Qt::FlatCap);
        c.p->setPen(groove);
        c.p->drawArc(ring, int(start * 16), int(-sweep * 16));
        c.p->setPen(QPen(accent, thick, Qt::SolidLine, Qt::FlatCap));
        c.p->drawArc(ring, int(start * 16), int(-sweep * t * 16));
        const qreal a = qDegreesToRadians(start - sweep * t);
        const QPointF dot(ring.center().x() + qCos(a) * d / 2, ring.center().y() - qSin(a) * d / 2);
        c.p->setPen(Qt::NoPen);
        c.p->setBrush(c.stateFill(accent));
        c.p->drawEllipse(dot, thick, thick);
        if (c.enabled() && c.focus()) {
            c.p->setBrush(Qt::NoBrush);
            c.p->setPen(QPen(c.theme.focus(), s.focusWidth));
            c.p->drawEllipse(ring.adjusted(-thick * 1.5, -thick * 1.5, thick * 1.5, thick * 1.5));
        }
        c.p->restore();
        return true;
    });

    // Dock title: label on the left, a line underneath. The float and close buttons
    // are separate widgets drawn through the tool button rules.
    r.control(QStyle::CE_DockWidgetTitle, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionDockWidget>();
        if (!o)
            return false;
        const Rules::Shape &s = c.theme.rules().shape;
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        const QRect rc = o->rect;
        c.p->fillRect(QRect(rc.left(), rc.bottom() - s.borderWidth + 1, rc.width(), s.borderWidth),
                      c.theme.border());
        const QRect text = st->subElementRect(QStyle::SE_DockWidgetTitleBarText, o, c.w)
                               .adjusted(s.padding, 0, 0, 0);
        const QString title = c.p->fontMetrics().elidedText(o->title, Qt::ElideRight, text.width());
        st->drawItemText(c.p,
                         text,
                         Qt::AlignVCenter | Qt::AlignLeft,
                         o->palette,
                         c.enabled(),
                         title,
                         QPalette::WindowText);
        return true;
    });

    // Tool box tab: a flat row with a rule under it, washed on hover and the tonal container when
    // it is the open page. The title (bold when open) is QCommonStyle's.
    r.control(QStyle::CE_ToolBoxTabShape, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        const bool open = c.opt->state & QStyle::State_Selected;
        const QRect rc = c.rect();
        // The row rests on what the tool box itself is painted with (its page panel); a row's own
        // option palette is not the same for every row.
        const QColor rest =
            c.w ? c.w->palette().color(c.w->backgroundRole()) : c.color(QPalette::Window);
        c.p->fillRect(rc, c.surfaceFill(rest, open && c.enabled()));
        c.p->fillRect(QRect(rc.left(), rc.bottom() - s.borderWidth + 1, rc.width(), s.borderWidth),
                      c.theme.role("borderRule", c.theme.border()));
        return true;
    });

    // Size grip: three dots on a diagonal.
    r.control(QStyle::CE_SizeGrip, [](const PaintContext &c) {
        c.p->save();
        c.p->setRenderHint(QPainter::Antialiasing);
        c.p->setPen(Qt::NoPen);
        c.p->setBrush(c.theme.border());
        const QRect rc = c.rect();
        const int step = qMax(3, qMin(rc.width(), rc.height()) / 4);
        const qreal rad = qMax(1, step / 4);
        const bool rtl = c.opt->direction == Qt::RightToLeft;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j <= i; ++j) {
                const qreal x = rtl ? rc.left() + 2 + j * step : rc.right() - 2 - j * step;
                c.p->drawEllipse(QPointF(x, rc.bottom() - 2 - (i - j) * step), rad, rad);
            }
        c.p->restore();
        return true;
    });

    // Rubber band: a see-through wash of the selection color with a line around it.
    r.control(QStyle::CE_RubberBand, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        QColor wash = c.theme.container();
        wash.setAlpha(80);
        box(c.p, c.rect(), 0, wash, c.theme.container(), s.borderWidth);
        return true;
    });
}

} // namespace rice
