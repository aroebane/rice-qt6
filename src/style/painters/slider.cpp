// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QSlider>

#include "registry.h"

namespace rice
{

namespace
{

// The groove is a thin trough along the slider, centred in the band of the handle. An even
// thickness keeps both of its edges on whole pixels.
int grooveThickness(const Theme &t)
{
    return qMax(4, t.rules().shape.indicatorSize / 3) & ~1;
}

QRectF grooveRect(const Theme &t, const QRect &r, bool horizontal)
{
    const qreal thick = grooveThickness(t);
    const QRectF g(r);
    if (horizontal)
        return QRectF(g.left(), g.center().y() - thick / 2, g.width(), thick);
    return QRectF(g.center().x() - thick / 2, g.top(), thick, g.height());
}

// What the design asks of the slider family for a part of this size; an element's own Radius
// replaces it.
Corners corners(const PaintContext &c, const QSizeF &size)
{
    if (c.el && c.el->radius >= 0)
        return Corners::uniform(c.el->radius);
    return c.theme.rules().corners(RICEDES_SLIDER, size);
}

// The marks along the slider, on the side(s) the widget asks for: one per tick interval, the
// ends longer. They stand in the band the handle leaves free, a pixel clear of the handle. The
// band is what QSlider reserves (its size hint) or the layout gives; the tick offset metric is
// QCommonStyle's, which places the handle's band in the widget.
void drawTicks(const PaintContext &c, const QStyleOptionSlider *o, const QRect &handle)
{
    const Theme &t = c.theme;
    const bool horizontal = o->orientation == Qt::Horizontal;
    const bool above = o->tickPosition & QSlider::TicksAbove;
    const bool below = o->tickPosition & QSlider::TicksBelow;
    const QStyle *st = c.w ? c.w->style() : QApplication::style();
    const int len = st->pixelMetric(QStyle::PM_SliderLength, o, c.w);
    const int available = (horizontal ? o->rect.width() : o->rect.height()) - len;
    int interval = o->tickInterval;
    if (interval <= 0) {
        interval = o->singleStep;
        if (QStyle::sliderPositionFromValue(o->minimum, o->maximum, interval, available) -
                QStyle::sliderPositionFromValue(o->minimum, o->maximum, 0, available) <
            3)
            interval = o->pageStep;
    }
    if (interval <= 0)
        interval = 1;
    const int bw = qMax(1, t.rules().shape.borderWidth);
    const QColor ink = c.enabled() ? t.border() : t.disabledBorder();
    // The band between the widget's edge and the handle, per side.
    const int nearRoom =
        (horizontal ? handle.top() - o->rect.top() : handle.left() - o->rect.left());
    const int farRoom =
        (horizontal ? o->rect.bottom() - handle.bottom() : o->rect.right() - handle.right());
    c.p->save();
    c.p->setRenderHint(QPainter::Antialiasing, false);
    const auto mark = [&](int pos, bool end) {
        const auto side = [&](int room, bool nearSide) {
            const int full = room - 1;
            const int length = end ? full : qMax(1, full - 1);
            if (full < 1)
                return;
            QRect r;
            if (horizontal) {
                const int x = o->rect.left() + pos - bw / 2;
                r = nearSide ? QRect(x, handle.top() - 1 - length, bw, length)
                             : QRect(x, handle.bottom() + 2, bw, length);
            } else {
                const int y = o->rect.top() + pos - bw / 2;
                r = nearSide ? QRect(handle.left() - 1 - length, y, length, bw)
                             : QRect(handle.right() + 2, y, length, bw);
            }
            c.p->fillRect(r, ink);
        };
        if (above)
            side(nearRoom, true);
        if (below)
            side(farRoom, false);
    };
    for (qint64 v = o->minimum; v <= qint64(o->maximum) + 1; v += interval) {
        if (v == qint64(o->maximum) + 1 && interval == 1)
            break;
        const int value = int(qMin<qint64>(v, o->maximum));
        const int pos = QStyle::sliderPositionFromValue(
                            o->minimum, o->maximum, value, available, o->upsideDown) +
                        len / 2;
        mark(pos, value == o->minimum || value == o->maximum);
    }
    c.p->restore();
}

} // namespace

void installSlider(Registry &r)
{
    r.complex(QStyle::CC_Slider, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionSlider>();
        if (!o)
            return false;
        const Theme &t = c.theme;
        const Rules::Shape &shape = t.rules().shape;
        const bool horizontal = o->orientation == Qt::Horizontal;
        const QWidget *w = c.w;
        const QStyle *st = w ? w->style() : QApplication::style();
        const QRect handle = st->subControlRect(QStyle::CC_Slider, o, QStyle::SC_SliderHandle, w);
        const QRectF groove = grooveRect(
            t, st->subControlRect(QStyle::CC_Slider, o, QStyle::SC_SliderGroove, w), horizontal);
        if (o->subControls & QStyle::SC_SliderTickmarks)
            drawTicks(c, o, handle);
        // The trough carries a quiet edge so it is seen where its fill is near the window's.
        const Corners trough = corners(c, groove.size());
        // The pointer over the slider does not touch the trough: only the knob answers to it.
        const QColor track =
            c.enabled() ? t.role("track", t.hover(c.color(QPalette::Button))) : t.disabledFill();
        box(c.p,
            groove,
            trough,
            track,
            c.enabled() ? t.divider() : t.disabledBorder(),
            shape.borderWidth);
        // The part from the start to the handle's centre is the value. The start is the left (the
        // right when upside down) of a horizontal slider and the bottom of a vertical one, which
        // is what upsideDown means there.
        QRectF filled = groove;
        if (horizontal)
            o->upsideDown ? filled.setLeft(handle.center().x())
                          : filled.setRight(handle.center().x());
        else
            o->upsideDown ? filled.setTop(handle.center().y())
                          : filled.setBottom(handle.center().y());
        box(c.p,
            filled,
            trough,
            c.enabled() ? t.primary() : t.disabledStrong(t.primary()),
            Qt::transparent,
            0);
        // The knob is hovered or pressed when the pointer is on it, not anywhere on the slider.
        ElementLook onKnob = c;
        const bool overKnob = o->activeSubControls & QStyle::SC_SliderHandle;
        onKnob.state.hover = c.state.hover && overKnob;
        onKnob.state.sunken = c.state.sunken && overKnob;
        const Look knob = onKnob.handle(c.enabled() ? t.primary() : c.color(QPalette::Button),
                                        c.color(QPalette::Window));
        const Corners round = corners(c, handle.size());
        if (c.enabled() && c.focus() && shape.focusWidth > 0) {
            // A ring round the knob, a gap of window colour, then the knob itself.
            box(c.p, handle, round, Qt::transparent, t.focus(), shape.focusWidth);
            const int d = shape.focusWidth + 1;
            const QRectF inner = QRectF(handle).adjusted(d, d, -d, -d);
            box(c.p, inner, corners(c, inner.size()), knob.fill, Qt::transparent, 0);
            return true;
        }
        box(c.p, handle, round, knob.fill, knob.border, shape.borderWidth + 1);
        return true;
    });
    const auto thickness = [](const Theme &t) { return t.rules().shape.indicatorSize + 2; };
    r.metric(QStyle::PM_SliderLength, thickness);
    r.metric(QStyle::PM_SliderControlThickness, thickness);
    r.metric(QStyle::PM_SliderThickness, thickness);
}

} // namespace rice
