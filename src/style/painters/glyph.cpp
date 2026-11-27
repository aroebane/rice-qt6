// SPDX-License-Identifier: GPL-3.0-or-later
// Small stroked glyphs shared by every family: chevrons (arrows, tree branches, sort
// order, spin buttons) and the tab close cross. One drawing routine, so they all match.
#include <QIconEngine>
#include <QToolButton>

#include "registry.h"

namespace rice
{

namespace
{

enum class Dir { Up, Down, Left, Right };

QColor ink(const PaintContext &c, QPalette::ColorRole role)
{
    const QColor base = c.color(role);
    return c.enabled() ? base : c.theme.disabledText(base);
}

// A chevron centred in r, pointing dir. Stroke grows with the glyph, never below 1.5 px.
void chevron(QPainter *p, const QRect &r, Dir dir, const QColor &color)
{
    const qreal side = qMin(r.width(), r.height());
    const qreal h = side * 0.28; // half the chevron's depth
    const QPointF c = QRectF(r).center();
    QPointF a, b, tip;
    switch (dir) {
    case Dir::Up:
        a = {-h * 1.4, h};
        tip = {0, -h};
        b = {h * 1.4, h};
        break;
    case Dir::Down:
        a = {-h * 1.4, -h};
        tip = {0, h};
        b = {h * 1.4, -h};
        break;
    case Dir::Left:
        a = {h, -h * 1.4};
        tip = {-h, 0};
        b = {h, h * 1.4};
        break;
    case Dir::Right:
        a = {-h, -h * 1.4};
        tip = {h, 0};
        b = {-h, h * 1.4};
        break;
    }
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    QPen pen(color, qMax<qreal>(1.5, side / 9));
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p->setPen(pen);
    p->setBrush(Qt::NoBrush);
    const QPointF pts[] = {c + a, c + tip, c + b};
    p->drawPolyline(pts, 3);
    p->restore();
}

// An arrow icon drawn as the same chevron, at whatever size the caller asks for.
class ArrowIcon : public QIconEngine
{
  public:
    ArrowIcon(Dir d, const QColor &ink, const QColor &disabledInk)
        : m_dir(d), m_ink(ink), m_disabled(disabledInk)
    {
    }
    void paint(QPainter *p, const QRect &r, QIcon::Mode mode, QIcon::State) override
    {
        chevron(p, r, m_dir, mode == QIcon::Disabled ? m_disabled : m_ink);
    }
    QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override
    {
        QPixmap px(size);
        px.fill(Qt::transparent);
        QPainter p(&px);
        paint(&p, QRect(QPoint(), size), mode, state);
        return px;
    }
    QIconEngine *clone() const override
    {
        return new ArrowIcon(*this);
    }

  private:
    Dir m_dir;
    QColor m_ink, m_disabled;
};

void addChevron(Registry &r, QStyle::PrimitiveElement e, Dir d, QPalette::ColorRole role)
{
    r.primitive(e, [d, role](const PaintContext &c) {
        chevron(c.p, c.rect(), d, ink(c, role));
        return true;
    });
}

} // namespace

QIcon arrowIcon(QStyle::StandardPixmap which, const Theme &theme, const QPalette &pal, bool rtl)
{
    Dir d;
    switch (which) {
    case QStyle::SP_ArrowUp:
        d = Dir::Up;
        break;
    case QStyle::SP_ArrowDown:
        d = Dir::Down;
        break;
    case QStyle::SP_ArrowLeft:
        d = Dir::Left;
        break;
    case QStyle::SP_ArrowRight:
        d = Dir::Right;
        break;
    case QStyle::SP_ArrowBack:
        d = rtl ? Dir::Right : Dir::Left;
        break;
    case QStyle::SP_ArrowForward:
        d = rtl ? Dir::Left : Dir::Right;
        break;
    default:
        return {};
    }
    const QColor ink = pal.color(QPalette::ButtonText);
    return QIcon(new ArrowIcon(d, ink, theme.disabledText(ink)));
}

void installGlyph(Registry &r)
{
    addChevron(r, QStyle::PE_IndicatorArrowUp, Dir::Up, QPalette::ButtonText);
    // The dropdown part of a split tool button is a strip as tall as the button: its arrow is the
    // size of the arrow of a menu entry, in the middle of the strip, not stretched to it.
    r.primitive(QStyle::PE_IndicatorArrowDown, [](const PaintContext &c) {
        QRect box = c.rect();
        if (qobject_cast<const QToolButton *>(c.w) && box.height() > box.width()) {
            const int side = qMin(box.width(), c.theme.rules().shape.indicatorSize / 2);
            QRect arrow(0, 0, side, side);
            arrow.moveCenter(box.center());
            box = arrow;
        }
        chevron(c.p, box, Dir::Down, ink(c, QPalette::ButtonText));
        return true;
    });
    addChevron(r, QStyle::PE_IndicatorArrowLeft, Dir::Left, QPalette::ButtonText);
    addChevron(r, QStyle::PE_IndicatorArrowRight, Dir::Right, QPalette::ButtonText);
    addChevron(r, QStyle::PE_IndicatorSpinUp, Dir::Up, QPalette::ButtonText);
    addChevron(r, QStyle::PE_IndicatorSpinDown, Dir::Down, QPalette::ButtonText);

    // Sort order in a header: the arrow points the way the column is ordered.
    r.primitive(QStyle::PE_IndicatorHeaderArrow, [](const PaintContext &c) {
        const auto *h = c.as<QStyleOptionHeader>();
        if (!h || h->sortIndicator == QStyleOptionHeader::None)
            return true;
        chevron(c.p,
                c.rect(),
                h->sortIndicator == QStyleOptionHeader::SortUp ? Dir::Up : Dir::Down,
                ink(c, QPalette::ButtonText));
        return true;
    });

    // Tree expander: right when closed, down when open. Nothing for leaves and lines.
    r.primitive(QStyle::PE_IndicatorBranch, [](const PaintContext &c) {
        if (!(c.opt->state & QStyle::State_Children))
            return true;
        // The same size as every other arrow, not the whole branch cell.
        const int sz = qMin(qMin(c.rect().width(), c.rect().height()),
                            c.theme.rules().shape.indicatorSize / 2 + 2);
        QRect g(0, 0, sz, sz);
        g.moveCenter(c.rect().center());
        chevron(c.p,
                g,
                (c.opt->state & QStyle::State_Open) ? Dir::Down : Dir::Right,
                ink(c, QPalette::Text));
        return true;
    });

    // Tab close: a cross, washed on hover and deeper when pressed.
    r.primitive(QStyle::PE_IndicatorTabClose, [](const PaintContext &c) {
        if (c.enabled() && (c.hover() || c.sunken()))
            box(c.p,
                c.rect(),
                c.corners(RICEDES_BUTTON),
                c.sunken() ? c.theme.pressed(c.color(QPalette::Window))
                           : c.theme.hover(c.color(QPalette::Window)),
                Qt::transparent,
                0);
        const qreal side = qMin(c.rect().width(), c.rect().height());
        const qreal h = side * 0.22;
        const QPointF m = QRectF(c.rect()).center();
        c.p->save();
        c.p->setRenderHint(QPainter::Antialiasing);
        QPen pen(ink(c, QPalette::WindowText), qMax<qreal>(1.5, side / 10));
        pen.setCapStyle(Qt::RoundCap);
        c.p->setPen(pen);
        c.p->drawLine(m + QPointF(-h, -h), m + QPointF(h, h));
        c.p->drawLine(m + QPointF(-h, h), m + QPointF(h, -h));
        c.p->restore();
        return true;
    });
    r.metric(QStyle::PM_TabCloseIndicatorWidth,
             [](const Theme &t) { return t.rules().shape.indicatorSize; });
    r.metric(QStyle::PM_TabCloseIndicatorHeight,
             [](const Theme &t) { return t.rules().shape.indicatorSize; });
}

} // namespace rice
