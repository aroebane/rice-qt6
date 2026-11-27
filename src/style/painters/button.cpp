// SPDX-License-Identifier: GPL-3.0-or-later
#include <QAbstractButton>
#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QRadioButton>
#include <QTabBar>

#include "registry.h"

namespace rice
{

namespace
{

// The ink a button's label takes in its state (the same rule as the Quick style): the palette's
// own when the state asks for nothing, the disabled text when it is off.
QColor
labelInk(const PaintContext &c, QPalette::ColorRole role, Rules::Emphasis family, bool chosen)
{
    const QColor own =
        c.opt->palette.color(c.enabled() ? QPalette::Active : QPalette::Disabled, role);
    if (!c.enabled())
        return own;
    const QColor given = c.text(
        QColor(), family, Rules::Emphasis::Outline, chosen, c.opt->palette.color(QPalette::Button));
    return given.isValid() ? given : own;
}

// An icon and its text side by side, the pair centred in `rect` with the design's spacing between
// them. Qt reserves 4 px between them but starts the text 2 px after the icon, which reads as
// one cramped glyph.
void iconAndText(const PaintContext &c,
                 const QRect &rect,
                 const QIcon &icon,
                 const QSize &iconSize,
                 const QString &text,
                 const QFont &font,
                 const QColor &ink,
                 bool on,
                 Qt::LayoutDirection dir)
{
    QPainter *p = c.p;
    QStyle *st = c.w ? c.w->style() : QApplication::style();
    const int gap = c.theme.rules().shape.spacing;
    const qreal dpr = p->device() ? p->device()->devicePixelRatio() : 1.0;
    const QPixmap px = tinted(icon.pixmap(iconSize,
                                          dpr,
                                          c.enabled() ? QIcon::Normal : QIcon::Disabled,
                                          on ? QIcon::On : QIcon::Off),
                              ink);
    const QSize ps = (QSizeF(px.size()) / px.devicePixelRatio()).toSize();
    int tf = Qt::TextShowMnemonic | Qt::TextSingleLine;
    if (!st->styleHint(QStyle::SH_UnderlineShortcut, c.opt, c.w))
        tf |= Qt::TextHideMnemonic;
    const QFontMetrics fm(font);
    const int room = qMax(0, rect.width() - ps.width() - gap);
    const QString shown =
        fm.horizontalAdvance(text) > room ? fm.elidedText(text, Qt::ElideRight, room) : text;
    const int tw = qMin(room, fm.boundingRect(rect, tf, shown).width());
    const int x0 = rect.x() + (rect.width() - (ps.width() + gap + tw)) / 2;
    const QRect iconRect = QStyle::visualRect(
        dir,
        rect,
        QRect(x0, rect.y() + (rect.height() - ps.height()) / 2, ps.width(), ps.height()));
    const QRect textRect =
        QStyle::visualRect(dir, rect, QRect(x0 + ps.width() + gap, rect.y(), tw, rect.height()));
    p->drawPixmap(iconRect.topLeft(), px);
    QPalette pal = c.opt->palette;
    pal.setColor(QPalette::ButtonText, ink);
    p->setFont(font);
    st->drawItemText(p,
                     textRect,
                     tf | Qt::AlignVCenter |
                         (p->layoutDirection() == dir ? Qt::AlignLeft : Qt::AlignRight),
                     pal,
                     c.enabled(),
                     shown,
                     QPalette::ButtonText);
}

} // namespace

void installButton(Registry &r)
{
    r.control(QStyle::CE_PushButtonLabel, [](const PaintContext &c) {
        const auto *b = c.as<QStyleOptionButton>();
        if (!b || b->icon.isNull() || b->text.isEmpty())
            return false; // Qt's own layout is right for an icon or a text alone
        QStyle *st = c.w ? c.w->style() : QApplication::style();
        QRect rect = b->rect;
        if (b->features & QStyleOptionButton::HasMenu) {
            const int mbi = st->pixelMetric(QStyle::PM_MenuButtonIndicator, b, c.w);
            rect = b->direction == Qt::LeftToRight ? rect.adjusted(0, 0, -mbi, 0)
                                                   : rect.adjusted(mbi, 0, 0, 0);
        }
        const bool chosen =
            (b->state & QStyle::State_On) || (b->features & QStyleOptionButton::DefaultButton);
        iconAndText(c,
                    rect,
                    b->icon,
                    b->iconSize,
                    b->text,
                    c.p->font(),
                    labelInk(c, QPalette::ButtonText, c.theme.rules().emphasis.button, chosen),
                    b->state & QStyle::State_On,
                    b->direction);
        return true;
    });
    r.control(QStyle::CE_ToolButtonLabel, [](const PaintContext &c) {
        const auto *t = c.as<QStyleOptionToolButton>();
        if (!t || t->icon.isNull() || t->text.isEmpty() ||
            (t->features & QStyleOptionToolButton::Arrow) ||
            t->toolButtonStyle != Qt::ToolButtonTextBesideIcon)
            return false;
        const int room = menuArrowRoom(c.theme, t);
        iconAndText(c,
                    t->direction == Qt::LeftToRight ? t->rect.adjusted(0, 0, -room, 0)
                                                    : t->rect.adjusted(room, 0, 0, 0),
                    t->icon,
                    t->rect.size().boundedTo(t->iconSize),
                    t->text,
                    t->font,
                    labelInk(c,
                             c.w ? c.w->foregroundRole() : QPalette::ButtonText,
                             Rules::Emphasis::Default,
                             t->state & QStyle::State_On),
                    t->state & QStyle::State_On,
                    t->direction);
        return true;
    });
    r.primitive(QStyle::PE_PanelButtonCommand, [](const PaintContext &c) {
        // The border carries focus only. Default and checked buttons are tonal containers.
        const auto *b = c.as<QStyleOptionButton>();
        const bool flat = b && (b->features & QStyleOptionButton::Flat);
        // A flat (link-like) button's resting border can be softer than a raised one's.
        const Rules::Emphasis family = c.theme.rules().emphasis.button;
        const bool tonal = c.on() || (b && (b->features & QStyleOptionButton::DefaultButton));
        const Look look =
            c.control(c.color(QPalette::Button),
                      flat ? c.theme.role("borderRestingLink", c.theme.border()) : c.theme.border(),
                      family,
                      Rules::Emphasis::Outline,
                      tonal);
        box(c.p, c.rect(), c.corners(RICEDES_BUTTON), look.fill, look.border, c.borderWidth());
        return true;
    });
    r.size(QStyle::CT_PushButton, [](const Theme &t, const QStyleOption *, const QSize &content) {
        const Rules::Shape &s = t.rules().shape;
        return QSize(content.width() + 2 * (s.padding + s.borderWidth),
                     qMax(s.controlHeight, content.height() + 2 * s.borderWidth + s.padding));
    });
    r.metric(QStyle::PM_ButtonMargin, [](const Theme &t) { return t.rules().shape.padding; });
    // Pressed buttons do not shift their label.
    r.metric(QStyle::PM_ButtonShiftHorizontal, [](const Theme &) { return 0; });
    r.metric(QStyle::PM_ButtonShiftVertical, [](const Theme &) { return 0; });
    // The ring is drawn round the element, with that element's corners: the whole check or
    // radio button (not its label) and the current tab, which keep to their own bounds; any
    // other ring reads the focus family and follows [Focus] Mode.
    r.primitive(QStyle::PE_FrameFocusRect, [](const PaintContext &c) {
        const Rules::Shape &s = c.theme.rules().shape;
        if (s.focusWidth <= 0 || !c.focus())
            return true;
        // A row of an item view shows its current state in its own fill (itemview.cpp): a frame
        // round the cell's text would be a second outline on top of the selected row.
        if (qobject_cast<const QAbstractItemView *>(c.w))
            return true;
        // A button or a tab already turns its own border to the focus colour; an inset ring on
        // top of it would be a second outline inside the first. Border mode draws over that
        // border and outer sits clear of it, so only inset is left out.
        const bool ownBorder =
            qobject_cast<const QAbstractButton *>(c.w) || qobject_cast<const QTabBar *>(c.w);
        const bool indicator =
            qobject_cast<const QCheckBox *>(c.w) || qobject_cast<const QRadioButton *>(c.w);
        if (ownBorder && !indicator && c.theme.rules().focus.mode == Rules::Focus::Mode::Inset)
            return true;
        QRect rect = c.ring(c.rect());
        ricedes_family_t family = RICEDES_FOCUS;
        if (qobject_cast<const QCheckBox *>(c.w) || qobject_cast<const QRadioButton *>(c.w)) {
            rect = c.w->rect();
            family = qobject_cast<const QCheckBox *>(c.w) ? RICEDES_CHECK : RICEDES_RADIO;
        } else if (qobject_cast<const QTabBar *>(c.w)) {
            // Inside the tab, off the page frame.
            rect = c.rect().adjusted(3, 3, -3, -3);
            family = RICEDES_TAB;
        }
        box(c.p,
            rect,
            c.theme.rules().corners(family, rect.size()),
            Qt::transparent,
            c.theme.focus(),
            s.focusWidth);
        return true;
    });
}

} // namespace rice
