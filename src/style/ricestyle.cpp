// SPDX-License-Identifier: GPL-3.0-or-later
#include "ricestyle.h"

#include <QtWidgets>
#include <cmath>

#include "hooks.h"
#include "paint.h"

namespace rice
{

RiceStyle::RiceStyle(const Rules &rules) : m_theme(rules)
{
    setObjectName(QStringLiteral("rice"));
    installAll(m_registry);
}

// The [Element.<id>] override of the element a QStyle enumerator belongs to, if the config
// gave one.
const Theme::Element *RiceStyle::override(HookKind kind, int value) const
{
    if (!m_theme.hasElements())
        return nullptr;
    const ElementDef *def = elementForHook(kind, value);
    return def ? m_theme.element(QString::fromLatin1(def->id)) : nullptr;
}

void RiceStyle::drawPrimitive(PrimitiveElement e,
                              const QStyleOption *o,
                              QPainter *p,
                              const QWidget *w) const
{
    if (const Painter *f = m_registry.primitive(e);
        f && (*f)({m_theme, o, p, w, override(HookKind::Primitive, e)}))
        return;
    QCommonStyle::drawPrimitive(e, o, p, w);
}

// What has to hear the pointer. A widget's option carries State_MouseOver from underMouse()
// (qstyleoption.cpp initFrom), but the widget repaints when the pointer enters or leaves only for
// a hover event (qwidget.cpp, HoverEnter/HoverLeave -> update()), which needs WA_Hover and which
// QCommonStyle never sets. So the widgets whose painters draw a hovered look ask for it here:
// the button-like ones (Fusion does the same), the field, and the widgets drawn in parts (a tab,
// a row, a group title).
static bool wantsHover(const QWidget *w)
{
    return qobject_cast<const QAbstractButton *>(w) || qobject_cast<const QComboBox *>(w) ||
           qobject_cast<const QProgressBar *>(w) || qobject_cast<const QScrollBar *>(w) ||
           qobject_cast<const QSplitterHandle *>(w) || qobject_cast<const QAbstractSlider *>(w) ||
           qobject_cast<const QAbstractSpinBox *>(w) || qobject_cast<const QLineEdit *>(w) ||
           qobject_cast<const QTabBar *>(w) || qobject_cast<const QGroupBox *>(w) ||
           w->inherits("QDockSeparator");
}

// An item view takes its hover (the row under the pointer) from its viewport.
static QWidget *hoverTarget(QWidget *w)
{
    if (const auto *v = qobject_cast<const QAbstractItemView *>(w))
        return v->viewport();
    return wantsHover(w) ? w : nullptr;
}

// The list a combo box pops up (not a list view of the application's own).
static bool isComboList(const QWidget *w)
{
    const auto *view = qobject_cast<const QAbstractItemView *>(w);
    for (const QWidget *p = view ? view->parentWidget() : nullptr; p; p = p->parentWidget())
        if (const auto *cb = qobject_cast<const QComboBox *>(p))
            return cb->view() == view;
    return false;
}

// A row of the combo box's list: at least the design's control height, as the Quick item
// delegate is.
static int listRowHeight(const Theme &t, int content)
{
    return qMax(t.rules().shape.controlHeight, content + t.rules().shape.padding);
}

// QCalendarWidget gives Saturday and Sunday a solid red of its own, set on its model: no painter of
// the style can reach it, and it ignores the theme. Take it over while the format is still Qt's.
static void weekendInk(QCalendarWidget *cal, const QColor &from, const QColor &to)
{
    for (const Qt::DayOfWeek day : {Qt::Saturday, Qt::Sunday}) {
        QTextCharFormat f = cal->weekdayTextFormat(day);
        if (f.foreground().style() != Qt::SolidPattern || f.foreground().color() != from)
            continue;
        f.setForeground(to);
        cal->setWeekdayTextFormat(day, f);
    }
}

void RiceStyle::polish(QWidget *w)
{
    QCommonStyle::polish(w);
    if (QWidget *t = hoverTarget(w))
        t->setAttribute(Qt::WA_Hover, true);
    if (auto *cal = qobject_cast<QCalendarWidget *>(w))
        weekendInk(cal, Qt::red, m_theme.accent());
    // A QScrollBar is opaque-painted: Qt does not clear it before a repaint. The bar paints only
    // its thumb over a transparent trough, so every old thumb position would stay on screen
    // while the thumb is dragged. Breeze, Adwaita and Fusion all turn this off.
    if (auto *slider = qobject_cast<QAbstractSlider *>(w))
        slider->setAttribute(Qt::WA_OpaquePaintEvent, false);
}

void RiceStyle::unpolish(QWidget *w)
{
    if (auto *cal = qobject_cast<QCalendarWidget *>(w))
        weekendInk(cal, m_theme.accent(), Qt::red);
    if (QWidget *t = hoverTarget(w))
        t->setAttribute(Qt::WA_Hover, false);
    if (auto *bar = qobject_cast<QScrollBar *>(w))
        bar->setAttribute(Qt::WA_OpaquePaintEvent, true); // what QScrollBar sets for itself
    QCommonStyle::unpolish(w);
}

// The label colour a button's state asks for, beside its fill (ElementLook::text, the one rule
// the Quick style shares). Invalid: the palette's own.
static QColor
labelInk(const Theme &t, QStyle::ControlElement e, const QStyleOption *o, const Theme::Element *el)
{
    if (!(o->state & QStyle::State_Enabled))
        return QColor();
    const Rules::Emphasis family =
        e == QStyle::CE_PushButtonLabel ? t.rules().emphasis.button : Rules::Emphasis::Default;
    bool chosen = o->state & QStyle::State_On; // checked, or a default button
    if (e == QStyle::CE_PushButtonLabel)
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o))
            chosen = chosen || (b->features & QStyleOptionButton::DefaultButton);
    const ElementLook c{t, el, PaintContext::stateOf(t, o, nullptr)};
    return c.text(
        QColor(), family, Rules::Emphasis::Outline, chosen, o->palette.color(QPalette::Button));
}

void RiceStyle::drawControl(ControlElement e,
                            const QStyleOption *o,
                            QPainter *p,
                            const QWidget *w) const
{
    if (const Painter *f = m_registry.control(e);
        f && (*f)({m_theme, o, p, w, override(HookKind::Control, e)}))
        return;
    if (e == CE_PushButtonLabel || e == CE_ToolButtonLabel || e == CE_ItemViewItem ||
        e == CE_ComboBoxLabel || e == CE_HeaderLabel) {
        // Qt paints these icons itself, so hand it an icon already in the text colour.
        const bool on = o->state & State_Enabled;
        const QPalette::ColorGroup g = on ? QPalette::Active : QPalette::Disabled;
        QPalette::ColorRole role = QPalette::ButtonText;
        if (e == CE_ToolButtonLabel && w)
            role = w->foregroundRole();
        else if (e == CE_ItemViewItem)
            role = (o->state & State_Selected) ? QPalette::HighlightedText : QPalette::Text;
        QColor ink = o->palette.color(g, role);
        QColor state = (e == CE_PushButtonLabel || e == CE_ToolButtonLabel)
                           ? labelInk(m_theme, e, o, override(HookKind::Control, e))
                           : QColor();
        // A selected row takes the profile's SelectText (flat by default).
        if (e == CE_ItemViewItem && (o->state & State_Selected) && (o->state & State_Enabled))
            if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(o))
                state = m_theme.slot(m_theme.rules().emphasis.row == Rules::Emphasis::Default
                                         ? Rules::Emphasis::Flat
                                         : m_theme.rules().emphasis.row,
                                     Rules::SelectText,
                                     v->palette.color(QPalette::Base));
        if (state.isValid())
            ink = state;
        const qreal dpr = p->device() ? p->device()->devicePixelRatio() : 1.0;
        auto retint = [&](QIcon &icon, const QSize &size) {
            if (icon.isNull())
                return false;
            const QPixmap px = icon.pixmap(size, dpr, QIcon::Normal, QIcon::Off);
            const QPixmap t = tinted(px, ink);
            if (t.cacheKey() == px.cacheKey())
                return false;
            icon = QIcon(t);
            return true;
        };
        // The text colour of a stateful button goes in through the option's palette.
        const auto inkPalette = [&](QPalette &pal) {
            if (!state.isValid())
                return false;
            pal.setColor(QPalette::ButtonText, state);
            pal.setColor(QPalette::WindowText, state);
            pal.setColor(role, state);
            return true;
        };
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o)) {
            QStyleOptionButton copy(*b);
            const bool recolored = inkPalette(copy.palette);
            if (retint(copy.icon, copy.iconSize) || recolored)
                return QCommonStyle::drawControl(e, &copy, p, w);
        } else if (const auto *t = qstyleoption_cast<const QStyleOptionToolButton *>(o)) {
            QStyleOptionToolButton copy(*t);
            const bool recolored = inkPalette(copy.palette);
            const int room = menuArrowRoom(m_theme, t);
            if (room)
                copy.rect = t->direction == Qt::LeftToRight ? t->rect.adjusted(0, 0, -room, 0)
                                                            : t->rect.adjusted(room, 0, 0, 0);
            if (retint(copy.icon, copy.iconSize) || recolored || room)
                return QCommonStyle::drawControl(e, &copy, p, w);
        } else if (const auto *v = qstyleoption_cast<const QStyleOptionViewItem *>(o)) {
            QStyleOptionViewItem copy(*v);
            const bool recolored = inkPalette(copy.palette);
            if (retint(copy.icon, copy.decorationSize) || recolored)
                return QCommonStyle::drawControl(e, &copy, p, w);
        } else if (const auto *c = qstyleoption_cast<const QStyleOptionComboBox *>(o)) {
            QStyleOptionComboBox copy(*c);
            if (retint(copy.currentIcon, copy.iconSize))
                return QCommonStyle::drawControl(e, &copy, p, w);
        } else if (const auto *h = qstyleoption_cast<const QStyleOptionHeader *>(o)) {
            QStyleOptionHeader copy(*h);
            const int sz = pixelMetric(PM_SmallIconSize, o, w);
            if (retint(copy.icon, QSize(sz, sz)))
                return QCommonStyle::drawControl(e, &copy, p, w);
        }
    }
    QCommonStyle::drawControl(e, o, p, w);
}

void RiceStyle::drawComplexControl(ComplexControl c,
                                   const QStyleOptionComplex *o,
                                   QPainter *p,
                                   const QWidget *w) const
{
    if (const Painter *f = m_registry.complex(c);
        f && (*f)({m_theme, o, p, w, override(HookKind::Complex, c)}))
        return;
    QCommonStyle::drawComplexControl(c, o, p, w);
}

int RiceStyle::pixelMetric(PixelMetric m, const QStyleOption *o, const QWidget *w) const
{
    // A scroll area's viewport is a plain rectangle. Inside a rounded frame its corners would
    // poke out past the arc, so the frame is as thick as the line plus the arc's sagitta
    // (r * (1 - 1/sqrt 2), about 0.3 r), which is where a square corner meets the arc.
    if (m == PM_DefaultFrameWidth && qobject_cast<const QAbstractScrollArea *>(w)) {
        const Rules &rules = m_theme.rules();
        const Corners c = rules.corners(RICEDES_FRAME, QSizeF(400, 300));
        qreal r = 0;
        for (int i = 0; i < 4; ++i)
            r = qMax(r, c.size[i]);
        return rules.shape.borderWidth + int(std::ceil(0.3 * r));
    }
    if (const Metric *f = m_registry.metric(m))
        return (*f)(m_theme);
    return QCommonStyle::pixelMetric(m, o, w);
}

// A check or radio button keeps this much room inside its box on each side, so the focus ring
// that surrounds the whole control never touches the indicator or the label.
static int ringRoom(const Theme &t)
{
    const Rules::Shape &s = t.rules().shape;
    return s.focusWidth > 0 ? s.focusWidth + 2 : 0;
}

QRect RiceStyle::subElementRect(SubElement e, const QStyleOption *o, const QWidget *w) const
{
    QRect r = QCommonStyle::subElementRect(e, o, w);
    const int room = ringRoom(m_theme);
    switch (e) {
    case SE_CheckBoxIndicator:
    case SE_RadioButtonIndicator:
        r.translate(o->direction == Qt::RightToLeft ? -room : room, 0);
        break;
    case SE_CheckBoxContents:
    case SE_RadioButtonContents:
        r.adjust(o->direction == Qt::RightToLeft ? 0 : room,
                 0,
                 o->direction == Qt::RightToLeft ? -room : 0,
                 0);
        break;
    default:
        break;
    }
    return r;
}

QSize RiceStyle::sizeFromContents(ContentsType t,
                                  const QStyleOption *o,
                                  const QSize &s,
                                  const QWidget *w) const
{
    QSize r;
    if (const SizeRule *f = m_registry.size(t))
        r = (*f)(m_theme, o, s);
    if (!r.isValid()) {
        r = QCommonStyle::sizeFromContents(t, o, s, w);
        if (t == CT_CheckBox || t == CT_RadioButton)
            r.rwidth() += 2 * ringRoom(m_theme);
    }
    // An icon beside a text is spaced by the design (painters/button.cpp); Qt's size hint leaves 4
    // px.
    const int extra = qMax(0, m_theme.rules().shape.spacing - 4);
    if (t == CT_PushButton) {
        if (const auto *b = qstyleoption_cast<const QStyleOptionButton *>(o);
            b && !b->icon.isNull() && !b->text.isEmpty())
            r.rwidth() += extra;
    } else if (t == CT_ToolButton) {
        r.rwidth() += menuArrowRoom(m_theme, qstyleoption_cast<const QStyleOptionToolButton *>(o));
        if (const auto *tb = qstyleoption_cast<const QStyleOptionToolButton *>(o);
            tb && !tb->icon.isNull() && !tb->text.isEmpty() &&
            tb->toolButtonStyle == Qt::ToolButtonTextBesideIcon &&
            !(tb->features & QStyleOptionToolButton::Arrow))
            r.rwidth() += extra;
    }
    // A row of the combo box's list is at least the design's control height tall, as the Quick
    // item delegate is; the list view's own rows keep Qt's size.
    if (t == CT_ItemViewItem && isComboList(w))
        r.rheight() = listRowHeight(m_theme, r.height());
    // [Element.<id>]: PaddingX and PaddingY replace the engine's padding on that axis, MinHeight
    // is a floor.
    if (const Theme::Element *el = override(HookKind::Contents, t)) {
        const int pad = m_theme.rules().shape.padding;
        if (el->padX >= 0)
            r.rwidth() += 2 * (el->padX - pad);
        if (el->padY >= 0)
            r.rheight() += 2 * (el->padY - pad);
        if (el->minHeight >= 0)
            r.rheight() = qMax(r.height(), el->minHeight);
    }
    return r;
}

QRect RiceStyle::subControlRect(ComplexControl c,
                                const QStyleOptionComplex *o,
                                SubControl sc,
                                const QWidget *w) const
{
    if (const RectRule *f = m_registry.rect(c)) {
        const QRect r = (*f)(m_theme, o, sc);
        if (!r.isNull())
            return r;
    }
    QRect r = QCommonStyle::subControlRect(c, o, sc, w);
    // The editor of an editable combo box stops short of the seam in front of the arrow.
    if (c == CC_ComboBox && sc == SC_ComboBoxEditField) {
        const auto *combo = qstyleoption_cast<const QStyleOptionComboBox *>(o);
        if (combo && combo->editable && combo->frame)
            r.adjust(0, 0, -m_theme.rules().shape.spacing / 2, 0);
    }
    return r;
}

// QCommonStyle's arrow icons are black bitmaps, unreadable on a dark window: draw them in the
// palette's ink. Every other standard icon is QCommonStyle's.
QIcon RiceStyle::standardIcon(StandardPixmap which, const QStyleOption *o, const QWidget *w) const
{
    const QPalette pal = o ? o->palette : w ? w->palette() : QGuiApplication::palette();
    const bool rtl = o ? o->direction == Qt::RightToLeft : w && w->isRightToLeft();
    const QIcon arrow = arrowIcon(which, m_theme, pal, rtl);
    return arrow.isNull() ? QCommonStyle::standardIcon(which, o, w) : arrow;
}

int RiceStyle::styleHint(StyleHint h,
                         const QStyleOption *o,
                         const QWidget *w,
                         QStyleHintReturn *r) const
{
    switch (h) {
    case SH_Menu_Scrollable:
    case SH_ComboBox_Popup:
        return 0;
    // QCommonStyle leaves the pointer out of menus: a menu row, a menu bar item and a combo
    // box list row take the pointer's row as the current one only when these are on.
    case SH_Menu_MouseTracking:
    case SH_MenuBar_MouseTracking:
    case SH_ComboBox_ListMouseTracking:
        return 1;
    case SH_Table_GridLineColor:
        return int(m_theme.divider().rgba());
    // The tip label is a plain window filled square behind the rounded box: a mask cuts it to the
    // design's corners (none when they are sharp).
    case SH_ToolTip_Mask: {
        auto *mask = qstyleoption_cast<QStyleHintReturnMask *>(r);
        if (!mask || !o)
            return 0;
        const PaintContext c(
            m_theme, o, nullptr, w, override(HookKind::Primitive, PE_PanelTipLabel));
        mask->region = tipMask(QRectF(o->rect), c.corners(RICEDES_BUTTON));
        return !mask->region.isEmpty() && mask->region != QRegion(o->rect);
    }
    default:
        return QCommonStyle::styleHint(h, o, w, r);
    }
}

} // namespace rice
