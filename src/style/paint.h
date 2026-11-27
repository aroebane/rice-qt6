// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// What a painter sees: the theme, the style option, the painter and the widget.
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPlainTextEdit>
#include <QStyleOption>
#include <QTextEdit>

#include "look.h"
#include "theme.h"

namespace rice
{

// The options of a QStyle call as an ElementLook: the state is read from the option once.
struct PaintContext : ElementLook {
    const QStyleOption *opt;
    QPainter *p;
    const QWidget *w;

    // `el` is the [Element.<id>] override of the element being drawn (null: none), found by the
    // central dispatch from the QStyle enumerator (hooks.h).
    PaintContext(const Theme &t,
                 const QStyleOption *o,
                 QPainter *painter,
                 const QWidget *widget,
                 const Theme::Element *element = nullptr)
        : ElementLook{t, element, stateOf(t, o, widget)}, opt(o), p(painter), w(widget)
    {
    }

    QRect rect() const
    {
        return opt->rect;
    }
    // The widget takes text: it shows its focus on any focus, as in every toolkit.
    static bool textual(const QWidget *w)
    {
        if (const auto *cb = qobject_cast<const QComboBox *>(w))
            return cb->isEditable();
        return qobject_cast<const QLineEdit *>(w) || qobject_cast<const QAbstractSpinBox *>(w) ||
               qobject_cast<const QTextEdit *>(w) || qobject_cast<const QPlainTextEdit *>(w);
    }
    // The state of the control the option describes. Focus is focus that is to be seen:
    // [Focus] Visible=keyboard shows it after a keyboard interaction (and always on a text
    // input); Visible=always shows it on a pointer-focused control too.
    static ControlState stateOf(const Theme &theme, const QStyleOption *o, const QWidget *w)
    {
        ControlState s;
        s.enabled = o->state & QStyle::State_Enabled;
        s.hover = o->state & QStyle::State_MouseOver;
        s.sunken = o->state & QStyle::State_Sunken;
        s.on = o->state & QStyle::State_On;
        s.focus = (o->state & QStyle::State_HasFocus) &&
                  (theme.rules().focus.always || (o->state & QStyle::State_KeyboardFocusChange) ||
                   textual(w));
        return s;
    }
    // The rect a ring of focusWidth, drawn inside its rect (box), takes round `edge` (the
    // control's border box), by [Focus] Mode: inset lies inside the border box, border covers
    // the border and reaches FocusWidth - BorderWidth past it, outer sits FocusOffset clear.
    QRect ring(const QRect &edge) const
    {
        const Rules::Shape &s = theme.rules().shape;
        int grow = 0;
        switch (theme.rules().focus.mode) {
        case Rules::Focus::Mode::Inset:
            break;
        case Rules::Focus::Mode::Border:
            grow = s.focusWidth - s.borderWidth;
            break;
        case Rules::Focus::Mode::Outer:
            grow = s.focusOffset + s.focusWidth;
            break;
        }
        return edge.adjusted(-grow, -grow, grow, grow);
    }
    QColor color(QPalette::ColorRole role) const
    {
        return opt->palette.color(role);
    }
    // What the design asks for this family, drawn in the current option's box; an element's
    // own Radius replaces it.
    Corners corners(ricedes_family_t f) const
    {
        if (el && el->radius >= 0)
            return Corners::uniform(el->radius);
        return theme.rules().corners(f, opt->rect.size());
    }

    template <class T> const T *as() const
    {
        return qstyleoption_cast<const T *>(opt);
    }
};

// One rounded box: fill, then a border drawn inside the rect.
// A symbolic icon is one flat grey shape with only its alpha varying. Such a pixmap is
// repainted in `ink` so it follows the theme; a coloured pixmap is returned untouched.
inline QPixmap tinted(const QPixmap &px, const QColor &ink)
{
    if (px.isNull() || !ink.isValid())
        return px;
    QImage img = px.toImage().convertToFormat(QImage::Format_ARGB32);
    QRgb first = 0;
    bool seen = false;
    for (int y = 0; y < img.height(); ++y) {
        const QRgb *row = reinterpret_cast<const QRgb *>(img.constScanLine(y));
        for (int x = 0; x < img.width(); ++x) {
            if (qAlpha(row[x]) < 32)
                continue;
            const QRgb c = qUnpremultiply(row[x]);
            const int lo = qMin(qRed(c), qMin(qGreen(c), qBlue(c)));
            const int hi = qMax(qRed(c), qMax(qGreen(c), qBlue(c)));
            if (hi - lo > 24)
                return px;
            if (!seen) {
                first = c;
                seen = true;
            } else if (qAbs(qRed(c) - qRed(first)) > 40) {
                return px;
            }
        }
    }
    if (!seen)
        return px;
    QPainter q(&img);
    q.setCompositionMode(QPainter::CompositionMode_SourceIn);
    q.fillRect(img.rect(), ink);
    q.end();
    QPixmap out = QPixmap::fromImage(img);
    out.setDevicePixelRatio(px.devicePixelRatio());
    return out;
}

inline void
box(QPainter *p, const QRectF &r, qreal radius, const QColor &fill, const QColor &border, qreal bw)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRectF in = bw > 0 ? r.adjusted(bw / 2, bw / 2, -bw / 2, -bw / 2) : r;
    const qreal rad = qMax<qreal>(0, qMin(radius, qMin(in.width(), in.height()) / 2));
    p->setBrush(fill.alpha() ? QBrush(fill) : Qt::NoBrush);
    if (bw > 0 && border.alpha())
        p->setPen(QPen(border, bw));
    else
        p->setPen(Qt::NoPen);
    p->drawRoundedRect(in, rad, rad);
    p->restore();
}

inline void box(QPainter *p,
                const QRectF &r,
                const Corners &corners,
                const QColor &fill,
                const QColor &border,
                qreal bw)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    const QRectF in = bw > 0 ? r.adjusted(bw / 2, bw / 2, -bw / 2, -bw / 2) : r;
    p->setBrush(fill.alpha() ? QBrush(fill) : Qt::NoBrush);
    if (bw > 0 && border.alpha())
        p->setPen(QPen(border, bw));
    else
        p->setPen(Qt::NoPen);
    p->drawPath(cornerPath(in, corners));
    p->restore();
}

// A tool button that opens its menu on a press (no split dropdown part) shows a small arrow in its
// corner, which Qt draws over the label. The label keeps clear of it by this much, on the side of
// the arrow; 0 for any other tool button. The arrow is 6 px wide and 1 px in from the edge.
inline int menuArrowRoom(const Theme &theme, const QStyleOptionToolButton *t)
{
    if (!t || !(t->features & QStyleOptionToolButton::HasMenu) ||
        (t->features & QStyleOptionToolButton::MenuButtonPopup))
        return 0;
    return 7 + theme.rules().shape.spacing;
}

// The standard arrow icons (calendar month buttons, back and forward) in the palette's button text,
// as vectors. A null icon for any other standard pixmap.
QIcon arrowIcon(QStyle::StandardPixmap which, const Theme &theme, const QPalette &pal, bool rtl);

// The region of a tool tip window: the box cut to its corners.
inline QRegion tipMask(const QRectF &box, const Corners &corners)
{
    return QRegion(cornerPath(box, corners).toFillPolygon().toPolygon());
}

} // namespace rice
