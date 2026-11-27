// SPDX-License-Identifier: GPL-3.0-or-later
#include "design.h"

#include <QtGlobal>
#include <algorithm>

namespace rice
{

Corners Corners::uniform(qreal radius)
{
    Corners c;
    for (int i = 0; i < 4; ++i) {
        c.kind[i] = radius > 0 ? RICEDES_TR_ROUNDED : RICEDES_TR_SHARP;
        c.size[i] = qMax<qreal>(0, radius);
    }
    return c;
}

Corners Corners::grown(qreal d) const
{
    Corners c = *this;
    for (int i = 0; i < 4; ++i)
        if (c.kind[i] != RICEDES_TR_CAPSULE && c.size[i] > 0)
            c.size[i] += d;
    return c;
}

QPainterPath cornerPath(const QRectF &r, const Corners &c)
{
    qreal s[4];
    for (int i = 0; i < 4; ++i)
        s[i] = c.kind[i] == RICEDES_TR_CAPSULE ? qMin(r.width(), r.height()) / 2
               : c.kind[i] == RICEDES_TR_SHARP ? 0
                                               : qMax<qreal>(0, c.size[i]);
    // Edges: top TL+TR, right TR+BR, bottom BR+BL, left BL+TL.
    qreal f = 1;
    const qreal sum[4] = {s[0] + s[1], s[1] + s[2], s[2] + s[3], s[3] + s[0]};
    const qreal len[4] = {r.width(), r.height(), r.width(), r.height()};
    for (int i = 0; i < 4; ++i)
        if (sum[i] > len[i] && sum[i] > 0)
            f = qMin(f, len[i] / sum[i]);
    for (qreal &v : s)
        v *= f;

    const qreal l = r.left(), t = r.top(), rt = r.right(), b = r.bottom();
    const auto round = [&](int i) {
        return c.kind[i] == RICEDES_TR_ROUNDED || c.kind[i] == RICEDES_TR_CAPSULE;
    };
    QPainterPath p;
    p.moveTo(l + s[0], t);
    p.lineTo(rt - s[1], t);
    if (round(1) && s[1] > 0)
        p.arcTo(QRectF(rt - 2 * s[1], t, 2 * s[1], 2 * s[1]), 90, -90);
    else
        p.lineTo(rt, t + s[1]);
    p.lineTo(rt, b - s[2]);
    if (round(2) && s[2] > 0)
        p.arcTo(QRectF(rt - 2 * s[2], b - 2 * s[2], 2 * s[2], 2 * s[2]), 0, -90);
    else
        p.lineTo(rt - s[2], b);
    p.lineTo(l + s[3], b);
    if (round(3) && s[3] > 0)
        p.arcTo(QRectF(l, b - 2 * s[3], 2 * s[3], 2 * s[3]), 270, -90);
    else
        p.lineTo(l, b - s[3]);
    p.lineTo(l, t + s[0]);
    if (round(0) && s[0] > 0)
        p.arcTo(QRectF(l, t, 2 * s[0], 2 * s[0]), 180, -90);
    else
        p.lineTo(l + s[0], t);
    p.closeSubpath();
    return p;
}

} // namespace rice
