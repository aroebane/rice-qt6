// SPDX-License-Identifier: GPL-3.0-or-later
#include "registry.h"

namespace rice
{

// Geometry of a scroll bar with no arrow buttons: the groove is the whole bar.
static QRect sliderRect(const Theme &t, const QStyleOptionSlider *o)
{
    const bool h = o->orientation == Qt::Horizontal;
    const int total = h ? o->rect.width() : o->rect.height();
    const int range = o->maximum - o->minimum;
    int len = total;
    if (range > 0)
        len = int(qint64(total) * o->pageStep / (range + o->pageStep));
    // The thumb keeps a minimum length, but never more than the bar itself: a bar shorter than
    // that minimum (a squeezed pane) would give qBound an inverted range, which aborts.
    len = qMin(qMax(3 * t.rules().shape.scrollBarWidth, len), qMax(total, 0));
    const int pos = QStyle::sliderPositionFromValue(
        o->minimum, o->maximum, o->sliderPosition, qMax(total - len, 0), o->upsideDown);
    return h ? QRect(o->rect.x() + pos, o->rect.y(), len, o->rect.height())
             : QRect(o->rect.x(), o->rect.y() + pos, o->rect.width(), len);
}

void installScrollBar(Registry &r)
{
    r.rect(QStyle::CC_ScrollBar,
           [](const Theme &t, const QStyleOptionComplex *oc, QStyle::SubControl sc) {
               const auto *o = qstyleoption_cast<const QStyleOptionSlider *>(oc);
               if (!o)
                   return QRect();
               const QRect s = sliderRect(t, o);
               const bool h = o->orientation == Qt::Horizontal;
               switch (sc) {
               case QStyle::SC_ScrollBarGroove:
                   return o->rect;
               case QStyle::SC_ScrollBarSlider:
                   return s;
               case QStyle::SC_ScrollBarSubPage:
                   return h ? QRect(o->rect.left(),
                                    o->rect.top(),
                                    s.left() - o->rect.left(),
                                    o->rect.height())
                            : QRect(o->rect.left(),
                                    o->rect.top(),
                                    o->rect.width(),
                                    s.top() - o->rect.top());
               case QStyle::SC_ScrollBarAddPage:
                   return h ? QRect(s.right() + 1,
                                    o->rect.top(),
                                    o->rect.right() - s.right(),
                                    o->rect.height())
                            : QRect(o->rect.left(),
                                    s.bottom() + 1,
                                    o->rect.width(),
                                    o->rect.bottom() - s.bottom());
               case QStyle::SC_ScrollBarSubLine:
               case QStyle::SC_ScrollBarAddLine:
                   return QRect(
                       o->rect.x(), o->rect.y(), 0, 1); // no buttons; non-null so it is used
               default:
                   return QRect();
               }
           });
    r.complex(QStyle::CC_ScrollBar, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionSlider>();
        if (!o)
            return false;
        const QRect slider = sliderRect(c.theme, o);
        const bool active = o->activeSubControls & QStyle::SC_ScrollBarSlider;
        // Nothing but the thumb is painted: the trough is transparent, so whatever lies
        // behind the bar shows wherever the thumb is not.
        if (!c.enabled() || o->maximum <= o->minimum)
            return true;
        // Three looks, each its own colour: at rest, under the pointer, held. The held thumb takes
        // the producer's own pressed colour, not a shade worked out from the hover one.
        const int level = (active && c.sunken()) ? 2 : (active || c.hover()) ? 1 : 0;
        const QColor thumb = c.theme.thumb(level);
        box(c.p, slider, c.corners(RICEDES_SCROLLBAR), thumb, Qt::transparent, 0);
        return true;
    });
    // The bar is exactly as thick as its thumb, as in rice-gtk2: no empty strip beside it.
    r.metric(QStyle::PM_ScrollBarExtent,
             [](const Theme &t) { return qMax(2, t.rules().shape.scrollBarWidth / 2); });
    r.metric(QStyle::PM_ScrollBarSliderMin,
             [](const Theme &t) { return 3 * t.rules().shape.scrollBarWidth; });
}

} // namespace rice
