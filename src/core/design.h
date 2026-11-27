// SPDX-License-Identifier: GPL-3.0-or-later
// Design profiles for Qt 6: the Qt half of rice-design. rice-design finds, inherits, validates and
// resolves what a family ASKS for; this file turns that into drawable geometry. Qt can draw every
// treatment exactly (QPainterPath) and any fractional length, except that a cut is drawn as a
// chamfer (the schema keeps them apart for backends that build a cut differently).
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QPainterPath>
#include <QRectF>
#include <QSizeF>
#include <rice-design/rice-design.h>

namespace rice
{

// One family's corners in CSS order: top-left, top-right, bottom-right, bottom-left.
// A capsule corner has size 0 here: its radius is half the short side of the box it is drawn in.
struct Corners {
    ricedes_treatment_t kind[4] = {
        RICEDES_TR_SHARP, RICEDES_TR_SHARP, RICEDES_TR_SHARP, RICEDES_TR_SHARP};
    qreal size[4] = {0, 0, 0, 0};

    static Corners uniform(qreal radius); // four rounded corners (sharp when radius <= 0)
    Corners grown(qreal d) const;         // sizes + d, for rings drawn outside a box
};

// The outline of r. Sizes are clamped like CSS does: when two neighbours do not fit on an edge,
// every size is scaled by one common factor. Chamfer and cut are both a diagonal.
QPainterPath cornerPath(const QRectF &r, const Corners &c);

} // namespace rice
