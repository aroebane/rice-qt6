// SPDX-License-Identifier: GPL-3.0-or-later
#include <QPainterPath>

#include "registry.h"

namespace rice
{

static QRectF indicatorRect(const PaintContext &c)
{
    const int side = qMin(c.rect().width(), c.rect().height());
    const QPointF centre = QRectF(c.rect()).center();
    return QRectF(centre.x() - side / 2.0, centre.y() - side / 2.0, side, side);
}

static bool isChecked(const PaintContext &c)
{
    return c.on() || c.opt->state & QStyle::State_NoChange;
}

// The look of an indicator and the ink of its mark: one recipe for both (core/look.h).
static Look toggleLook(const PaintContext &c)
{
    return c.indicator(c.color(QPalette::Base), isChecked(c), c.theme.rules().emphasis.input);
}

static QColor markInk(const PaintContext &c, const Look &look)
{
    return c.mark(look, c.on(), c.color(QPalette::Window), c.color(QPalette::Text));
}

void installToggle(Registry &r)
{
    r.primitive(QStyle::PE_IndicatorCheckBox, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        const QRectF rc = indicatorRect(c);
        const bool checked = isChecked(c);
        const Look look = toggleLook(c);
        box(c.p, rc, c.corners(RICEDES_CHECK), look.fill, look.border, s.borderWidth);
        if (checked) {
            const QColor ink = markInk(c, look);
            c.p->save();
            c.p->setRenderHint(QPainter::Antialiasing);
            c.p->setPen(QPen(
                ink, qMax<qreal>(1.5, rc.width() / 8), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            QPainterPath path;
            if (c.opt->state & QStyle::State_NoChange) {
                path.moveTo(rc.left() + rc.width() * 0.28, rc.center().y());
                path.lineTo(rc.right() - rc.width() * 0.28, rc.center().y());
            } else {
                path.moveTo(rc.left() + rc.width() * 0.26, rc.top() + rc.height() * 0.52);
                path.lineTo(rc.left() + rc.width() * 0.43, rc.top() + rc.height() * 0.68);
                path.lineTo(rc.left() + rc.width() * 0.74, rc.top() + rc.height() * 0.32);
            }
            c.p->setBrush(Qt::NoBrush);
            c.p->drawPath(path);
            c.p->restore();
        }
        return true;
    });
    r.primitive(QStyle::PE_IndicatorRadioButton, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        const QRectF rc = indicatorRect(c);
        const Look look = toggleLook(c);
        box(c.p, rc, c.corners(RICEDES_RADIO), look.fill, look.border, s.borderWidth);
        if (c.on()) {
            const QColor ink = markInk(c, look);
            const qreal d = rc.width() * 0.34;
            // The dot is the ring's shape at its own size: a square radio holds a square dot.
            box(c.p,
                QRectF(rc.center().x() - d / 2, rc.center().y() - d / 2, d, d),
                c.theme.rules().corners(RICEDES_RADIO, QSizeF(d, d)),
                ink,
                Qt::transparent,
                0);
        }
        return true;
    });
    const auto size = [](const Theme &t) { return t.rules().shape.indicatorSize; };
    r.metric(QStyle::PM_IndicatorWidth, size);
    r.metric(QStyle::PM_IndicatorHeight, size);
    r.metric(QStyle::PM_ExclusiveIndicatorWidth, size);
    r.metric(QStyle::PM_ExclusiveIndicatorHeight, size);
    r.metric(QStyle::PM_CheckBoxLabelSpacing,
             [](const Theme &t) { return t.rules().shape.spacing; });
    r.metric(QStyle::PM_RadioButtonLabelSpacing,
             [](const Theme &t) { return t.rules().shape.spacing; });
}

} // namespace rice
