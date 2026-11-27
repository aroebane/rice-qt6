// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>

#include "registry.h"

namespace rice
{

void installField(Registry &r)
{
    r.primitive(QStyle::PE_FrameLineEdit, [](const PaintContext &c) {
        const Rules::Emphasis family = c.theme.rules().emphasis.input;
        const Look look = c.field(c.color(QPalette::Base), c.theme.border(), family);
        box(c.p, c.rect(), c.corners(RICEDES_INPUT), look.fill, look.border, c.borderWidth());
        return true;
    });
    // The editor inside a spin box or an editable combo box paints no panel: its parent has
    // already drawn the field, and a square panel would cover the field's rounded corners.
    r.primitive(QStyle::PE_PanelLineEdit, [](const PaintContext &c) {
        const QWidget *parent = c.w ? c.w->parentWidget() : nullptr;
        return qobject_cast<const QAbstractSpinBox *>(parent) ||
               qobject_cast<const QComboBox *>(parent);
    });
    // QCommonStyle does not draw combo boxes at all.
    r.complex(QStyle::CC_ComboBox, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionComboBox>();
        if (!o)
            return false;
        const Rules::Shape &s = c.theme.rules().shape;
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        const bool open = o->state & QStyle::State_On; // the popup is showing
        const Rules::Emphasis family = c.theme.rules().emphasis.input;
        const QColor fill = o->editable
                                ? (c.enabled() ? c.restFill(c.color(QPalette::Base), family)
                                               : c.theme.disabledFill())
                                : c.surfaceFill(c.restFill(c.color(QPalette::Button), family));
        const QColor edge = open && c.enabled()
                                ? c.theme.focus()
                                : c.boundary(c.restBorder(c.theme.border(), family));
        const auto look = c.profile({fill, edge},
                                    family,
                                    Rules::Emphasis::Outline,
                                    false,
                                    c.color(o->editable ? QPalette::Base : QPalette::Button));
        if (o->frame)
            box(c.p,
                o->rect,
                c.corners(RICEDES_INPUT),
                look.fill,
                open && c.enabled() ? edge : look.border,
                c.borderWidth());
        const QRect arrow =
            st->subControlRect(QStyle::CC_ComboBox, o, QStyle::SC_ComboBoxArrow, c.w);
        if (o->editable && o->frame) {
            // The arrow of an editable combo is a button joined to the field: washed when
            // pointed at or pressed, behind a seam.
            if (c.enabled() && (o->activeSubControls & QStyle::SC_ComboBoxArrow)) {
                c.p->save();
                c.p->setRenderHint(QPainter::Antialiasing);
                c.p->setClipPath(
                    cornerPath(QRectF(o->rect).adjusted(
                                   s.borderWidth, s.borderWidth, -s.borderWidth, -s.borderWidth),
                               c.corners(RICEDES_INPUT)));
                const QColor base = c.color(QPalette::Base);
                c.p->fillRect(arrow, c.sunken() ? c.theme.pressed(base) : c.theme.hover(base));
                c.p->restore();
            }
            c.p->fillRect(QRect(arrow.left(),
                                o->rect.top() + s.borderWidth,
                                s.borderWidth,
                                o->rect.height() - 2 * s.borderWidth),
                          c.theme.border());
        }
        QStyleOption a;
        a.rect = QRect(0, 0, s.indicatorSize / 2, s.indicatorSize / 2);
        a.rect.moveCenter(arrow.center());
        a.palette = o->palette;
        a.state = o->state;
        st->drawPrimitive(QStyle::PE_IndicatorArrowDown, &a, c.p, c.w);
        // QComboBox draws the label itself after this returns.
        return true;
    });
    // Spin box: one field, the arrows in a column on the right behind a seam. A pointed or
    // pressed arrow is washed; an arrow that cannot step is dimmed.
    r.complex(QStyle::CC_SpinBox, [](const PaintContext &c) {
        const auto *o = c.as<QStyleOptionSpinBox>();
        if (!o)
            return false;
        const Rules::Shape &s = c.theme.rules().shape;
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        const Corners cr = c.corners(RICEDES_INPUT);
        const QColor base = c.color(QPalette::Base);
        const QColor line = c.theme.border();
        if (o->frame)
            box(c.p,
                o->rect,
                cr,
                c.enabled() ? base : c.theme.disabledFill(),
                c.boundary(line),
                s.borderWidth);
        if (o->buttonSymbols == QAbstractSpinBox::NoButtons)
            return true;
        const QRect up = st->subControlRect(QStyle::CC_SpinBox, o, QStyle::SC_SpinBoxUp, c.w);
        const QRect down = st->subControlRect(QStyle::CC_SpinBox, o, QStyle::SC_SpinBoxDown, c.w);
        const struct {
            QRect rc;
            QStyle::SubControl sc;
            bool can;
            QStyle::PrimitiveElement arrow;
        } parts[] = {{up,
                      QStyle::SC_SpinBoxUp,
                      bool(o->stepEnabled & QAbstractSpinBox::StepUpEnabled),
                      QStyle::PE_IndicatorArrowUp},
                     {down,
                      QStyle::SC_SpinBoxDown,
                      bool(o->stepEnabled & QAbstractSpinBox::StepDownEnabled),
                      QStyle::PE_IndicatorArrowDown}};
        c.p->save();
        c.p->setRenderHint(QPainter::Antialiasing);
        c.p->setClipPath(cornerPath(
            QRectF(o->rect).adjusted(s.borderWidth, s.borderWidth, -s.borderWidth, -s.borderWidth),
            cr));
        for (const auto &part : parts) {
            if (c.enabled() && part.can && (o->activeSubControls & part.sc))
                c.p->fillRect(part.rc, c.sunken() ? c.theme.pressed(base) : c.theme.hover(base));
        }
        c.p->restore();
        const QRect col = up.united(down);
        c.p->fillRect(QRect(col.left(),
                            o->rect.top() + s.borderWidth,
                            s.borderWidth,
                            o->rect.height() - 2 * s.borderWidth),
                      line);
        for (const auto &part : parts) {
            QStyleOption a;
            a.rect = QRect(0, 0, s.indicatorSize / 2, s.indicatorSize / 2);
            a.rect.moveCenter(part.rc.center());
            a.palette = o->palette;
            a.state = o->state;
            if (!part.can)
                a.state &= ~QStyle::State_Enabled;
            st->drawPrimitive(part.arrow, &a, c.p, c.w);
        }
        return true;
    });
    r.size(QStyle::CT_LineEdit, [](const Theme &t, const QStyleOption *, const QSize &content) {
        const Rules::Shape &s = t.rules().shape;
        return QSize(content.width() + 2 * s.padding,
                     qMax(s.controlHeight, content.height() + 2 * s.borderWidth));
    });
    r.size(QStyle::CT_ComboBox, [](const Theme &t, const QStyleOption *, const QSize &content) {
        const Rules::Shape &s = t.rules().shape;
        return QSize(content.width() + 2 * s.padding + s.indicatorSize,
                     qMax(s.controlHeight, content.height()));
    });
    r.size(QStyle::CT_SpinBox, [](const Theme &t, const QStyleOption *, const QSize &content) {
        const Rules::Shape &s = t.rules().shape;
        return QSize(content.width() + 2 * s.padding, qMax(s.controlHeight, content.height()));
    });
}

} // namespace rice
