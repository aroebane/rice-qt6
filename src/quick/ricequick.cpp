// SPDX-License-Identifier: GPL-3.0-or-later
// QML side of rice-qt6: one singleton, `Rice`, that hands the same Theme and Rules the
// widget style uses to the Quick Controls style in qml/. The QML files only read it.
#include <QQmlEngine>
#include <QQmlExtensionPlugin>
#include <QtQml>

#include "look.h"
#include "theme.h"

namespace
{

class Rice : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QColor background READ background_ CONSTANT)
    Q_PROPERTY(QColor surface READ surface_ CONSTANT)
    Q_PROPERTY(QColor surfaceVariant READ surfaceVariant_ CONSTANT)
    Q_PROPERTY(QColor elevated READ elevated_ CONSTANT)
    Q_PROPERTY(QColor textMuted READ textMuted_ CONSTANT)
    Q_PROPERTY(QColor positive READ positive_ CONSTANT)
    Q_PROPERTY(QColor warning READ warning_ CONSTANT)
    Q_PROPERTY(QColor negative READ negative_ CONSTANT)
    Q_PROPERTY(QColor outline READ outline_ CONSTANT)
    Q_PROPERTY(QColor scrim READ scrim_ CONSTANT)
    Q_PROPERTY(QColor window READ window CONSTANT)
    Q_PROPERTY(QColor windowText READ windowText CONSTANT)
    Q_PROPERTY(QColor base READ base CONSTANT)
    Q_PROPERTY(QColor text READ text CONSTANT)
    Q_PROPERTY(QColor button READ button CONSTANT)
    Q_PROPERTY(QColor buttonText READ buttonText CONSTANT)
    Q_PROPERTY(QColor accent READ accent CONSTANT)
    Q_PROPERTY(QColor primary READ primary CONSTANT)
    Q_PROPERTY(QColor primaryText READ primaryText CONSTANT)
    Q_PROPERTY(QColor current READ current CONSTANT)
    Q_PROPERTY(QColor currentContainer READ currentContainer CONSTANT)
    Q_PROPERTY(QColor currentText READ currentText CONSTANT)
    Q_PROPERTY(QColor container READ container CONSTANT)
    Q_PROPERTY(QColor containerText READ containerText CONSTANT)
    Q_PROPERTY(QColor border READ border CONSTANT)
    Q_PROPERTY(QColor focus READ focus CONSTANT)
    Q_PROPERTY(QColor toolTipBase READ toolTipBase CONSTANT)
    Q_PROPERTY(QColor toolTipText READ toolTipText CONSTANT)
    Q_PROPERTY(QColor disabledText READ disabledText CONSTANT)
    Q_PROPERTY(qreal radius READ radius CONSTANT)
    Q_PROPERTY(int borderWidth READ borderWidth CONSTANT)
    Q_PROPERTY(int focusWidth READ focusWidth CONSTANT)
    Q_PROPERTY(int spacing READ spacing CONSTANT)
    Q_PROPERTY(int padding READ padding CONSTANT)
    Q_PROPERTY(int controlHeight READ controlHeight CONSTANT)
    Q_PROPERTY(int scrollBarWidth READ scrollBarWidth CONSTANT)
    Q_PROPERTY(int indicatorSize READ indicatorSize CONSTANT)
    Q_PROPERTY(int motionDuration READ motionDuration CONSTANT)
  public:
    // The families of controls a style file speaks of: each has an emphasis ([Emphasis]) and a
    // corner family of the design.
    enum Family {
        Button,
        Input,
        Combo,
        Tab,
        Row,
        MenuItem,
        Check,
        Radio,
        Menu,
        Frame,
        Tooltip,
        Handle,
        MenuBarItem,
        Switch
    };
    Q_ENUM(Family)
    // What a control is doing, as the bits of `flags`; the QML reads its own properties for them.
    enum Flag {
        Enabled = 1,
        Hovered = 2,
        Down = 4,
        Selected = 8, // checked, highlighted, current
        ActiveFocus = 16,
        VisualFocus = 32, // focus reached by keyboard
        Textual = 64      // a text input: it shows focus on any focus
    };
    Q_ENUM(Flag)

    explicit Rice(QObject *parent = nullptr) : QObject(parent), m_theme(rice::Rules::load()) {}

    QColor background_() const
    {
        return m_theme.rules().colors.shell.background;
    }
    QColor surface_() const
    {
        return m_theme.rules().colors.shell.surface;
    }
    QColor surfaceVariant_() const
    {
        return m_theme.rules().colors.shell.surfaceVariant;
    }
    QColor elevated_() const
    {
        // What a menu is filled with, as the widget menu paints it (the button colour when the
        // producer names none).
        return m_theme.paintColor(QStringLiteral("@elevated"));
    }
    QColor textMuted_() const
    {
        return m_theme.rules().colors.shell.textMuted;
    }
    QColor positive_() const
    {
        return m_theme.rules().colors.shell.positive;
    }
    QColor warning_() const
    {
        return m_theme.rules().colors.shell.warning;
    }
    QColor negative_() const
    {
        return m_theme.rules().colors.shell.negative;
    }
    QColor outline_() const
    {
        return m_theme.rules().colors.shell.outline;
    }
    QColor scrim_() const
    {
        return m_theme.rules().colors.shell.scrim;
    }
    QColor window() const
    {
        return p(QPalette::Window);
    }
    QColor windowText() const
    {
        return p(QPalette::WindowText);
    }
    QColor base() const
    {
        return p(QPalette::Base);
    }
    QColor text() const
    {
        return p(QPalette::Text);
    }
    QColor button() const
    {
        return p(QPalette::Button);
    }
    QColor buttonText() const
    {
        return p(QPalette::ButtonText);
    }
    QColor accent() const
    {
        return m_theme.accent();
    }
    QColor primary() const
    {
        return m_theme.primary();
    }
    QColor primaryText() const
    {
        return m_theme.primaryText();
    }
    QColor current() const
    {
        return m_theme.current();
    }
    QColor currentContainer() const
    {
        return m_theme.currentContainer();
    }
    QColor currentText() const
    {
        return m_theme.currentText();
    }
    QColor container() const
    {
        return m_theme.container();
    }
    QColor containerText() const
    {
        return m_theme.containerText();
    }
    QColor border() const
    {
        return m_theme.border();
    }
    QColor focus() const
    {
        return m_theme.focus();
    }
    QColor toolTipBase() const
    {
        return p(QPalette::ToolTipBase);
    }
    QColor toolTipText() const
    {
        return p(QPalette::ToolTipText);
    }
    QColor disabledText() const
    {
        return m_theme.palette().color(QPalette::Disabled, QPalette::WindowText);
    }
    qreal radius() const
    {
        return m_theme.rules().shape.radius;
    }
    int borderWidth() const
    {
        return m_theme.rules().shape.borderWidth;
    }
    int focusWidth() const
    {
        return m_theme.rules().shape.focusWidth;
    }
    int spacing() const
    {
        return m_theme.rules().shape.spacing;
    }
    int padding() const
    {
        return m_theme.rules().shape.padding;
    }
    int controlHeight() const
    {
        return m_theme.rules().shape.controlHeight;
    }
    int scrollBarWidth() const
    {
        return m_theme.rules().shape.scrollBarWidth;
    }
    int indicatorSize() const
    {
        return m_theme.rules().shape.indicatorSize;
    }
    // [Motion]: how long a state change takes, in milliseconds; 0 when motion is off.
    int motionDuration() const
    {
        const rice::Rules::Motion &m = m_theme.rules().motion;
        return m.enabled ? m.duration : 0;
    }

    // State layers, the same as the widget painters: a wash of text over the fill.
    Q_INVOKABLE QColor hover(const QColor &fill) const
    {
        return m_theme.hover(fill);
    }
    Q_INVOKABLE QColor pressed(const QColor &fill) const
    {
        return m_theme.pressed(fill);
    }
    // The fill of a control for its state: base fill, then the wash.
    Q_INVOKABLE QColor state(const QColor &fill, bool hovered, bool down) const
    {
        return down ? m_theme.pressed(fill) : hovered ? m_theme.hover(fill) : fill;
    }

    // What an element looks like in a state: the same model as the widget painters (core/look.h).
    // `element` is the manifest id the [Element.<id>] override is looked up under. The control's
    // own fill, border and label colour are what the style draws when nothing is configured; the
    // result moves them by the family's [Emphasis], the override and the producer's slots.
    // Returns fill, border, text, radius and borderWidth.
    Q_INVOKABLE QVariantMap look(const QString &element,
                                 int family,
                                 int flags,
                                 const QColor &ownFill,
                                 const QColor &ownBorder,
                                 const QColor &ownText,
                                 qreal width,
                                 qreal height) const
    {
        QVariantMap out =
            lookOf(element, family, flags, ownFill, ownBorder, ownText, width, height);
        // A colour animation blends red, green, blue and alpha one by one, so a fade from or to
        // plain transparent (black, no alpha) passes through a dark shade: the flicker of a menu
        // item or flat button under the pointer. A transparent fill or border takes the colour
        // it fades to instead, with no alpha, and the fade is then a straight line.
        for (const char *slot : {"fill", "border"}) {
            const QString key = QLatin1String(slot);
            if (out.value(key).value<QColor>().alpha() != 0)
                continue;
            const QColor target = lookOf(element,
                                         family,
                                         flags | Hovered | Selected,
                                         ownFill,
                                         ownBorder,
                                         ownText,
                                         width,
                                         height)
                                      .value(key)
                                      .value<QColor>();
            if (target.alpha() == 0)
                continue;
            QColor clear = target;
            clear.setAlpha(0);
            out[key] = clear;
        }
        return out;
    }

  private:
    QVariantMap lookOf(const QString &element,
                       int family,
                       int flags,
                       const QColor &ownFill,
                       const QColor &ownBorder,
                       const QColor &ownText,
                       qreal width,
                       qreal height) const
    {
        const rice::Rules &rules = m_theme.rules();
        const Info info = infoOf(Family(family));
        const rice::Theme::Element *el = m_theme.element(element);
        rice::ControlState st;
        st.enabled = flags & Enabled;
        st.hover = flags & Hovered;
        st.sunken = flags & Down;
        st.on = flags & Selected;
        st.focus = rules.focus.always
                       ? (flags & ActiveFocus)
                       : ((flags & VisualFocus) || ((flags & Textual) && (flags & ActiveFocus)));
        const rice::ElementLook c{m_theme, el, st};
        const bool selected = flags & Selected;
        const QColor window = p(QPalette::Window);
        const rice::Rules::Emphasis family_ = info.emphasis(rules);
        QVariantMap out;
        rice::Look l;
        QColor label;
        switch (Family(family)) {
        case Input:
            l = c.field(ownFill, ownBorder, family_);
            label = c.text(ownText, family_, info.dflt, false, ownFill);
            break;
        case Check:
        case Radio:
        case Switch:
            l = c.indicator(ownFill, selected, family_);
            label = c.text(ownText, family_, info.dflt, false, window);
            out[QStringLiteral("mark")] = c.mark(l, selected, window, ownText);
            break;
        case MenuItem: {
            // The current item is the hover wash of the menu's own surface (what the popup is
            // filled with, as in the widget menu); the profile's select slots replace it.
            const QColor surface = m_theme.paintColor(QStringLiteral("@elevated"));
            const bool lit = selected && c.enabled();
            l = c.profile({lit ? m_theme.hover(surface) : QColor(Qt::transparent), Qt::transparent},
                          family_,
                          info.dflt,
                          lit,
                          surface);
            const QColor given = lit ? c.selectText(family_, info.dflt, surface) : QColor();
            label = !c.enabled() ? m_theme.disabledText(ownText)
                                 : (c.el && c.el->text.isValid() ? c.el->text
                                    : given.isValid()            ? given
                                                                 : ownText);
            break;
        }
        case Handle:
            l = c.handle(ownFill, ownBorder);
            label = ownText;
            break;
        default:
            l = c.control(ownFill, ownBorder, family_, info.dflt, selected, window);
            label = c.text(ownText, family_, info.dflt, selected, c.restFill(ownFill, family_));
            break;
        }
        out[QStringLiteral("fill")] = l.fill;
        out[QStringLiteral("border")] = l.border;
        out[QStringLiteral("text")] = label;
        out[QStringLiteral("radius")] = radiusOf(el, info.design, width, height);
        out[QStringLiteral("borderWidth")] = c.borderWidth();
        return out;
    }

  public:
    // The bits of `flags` for look(), from a control's own properties (so QML tracks them).
    Q_INVOKABLE int flags(bool enabled,
                          bool hovered,
                          bool down,
                          bool selected,
                          bool activeFocus,
                          bool visualFocus,
                          bool textual = false) const
    {
        return (enabled ? Enabled : 0) | (hovered ? Hovered : 0) | (down ? Down : 0) |
               (selected ? Selected : 0) | (activeFocus ? ActiveFocus : 0) |
               (visualFocus ? VisualFocus : 0) | (textual ? Textual : 0);
    }
    // The corner radius of a box of the family's design (an [Element] Radius replaces it). A
    // capsule is half the short side, a sharp or cut corner is square: a Rectangle has no cut.
    Q_INVOKABLE qreal radiusFor(int family, qreal width, qreal height) const
    {
        return radiusOf(nullptr, infoOf(Family(family)).design, width, height);
    }

  private:
    struct Info {
        rice::Rules::Emphasis rice::Rules::Emphasized::*field;
        rice::Rules::Emphasis dflt;
        ricedes_family_t design;
        rice::Rules::Emphasis emphasis(const rice::Rules &r) const
        {
            return r.emphasis.*field;
        }
    };
    static Info infoOf(Family f)
    {
        using E = rice::Rules::Emphasis;
        using M = rice::Rules::Emphasized;
        switch (f) {
        case Input:
            return {&M::input, E::Outline, RICEDES_INPUT};
        case Combo:
            return {&M::input, E::Outline, RICEDES_INPUT};
        case Tab:
            return {&M::tab, E::Flat, RICEDES_TAB};
        case Row:
            return {&M::row, E::Flat, RICEDES_ROW};
        case MenuItem:
            return {&M::menuItem, E::Flat, RICEDES_ROW};
        case Check:
            return {&M::input, E::Outline, RICEDES_CHECK};
        case Radio:
            return {&M::input, E::Outline, RICEDES_RADIO};
        case Switch:
            return {&M::input, E::Outline, RICEDES_SWITCH};
        case Menu:
            return {&M::menuItem, E::Outline, RICEDES_MENU};
        case Frame:
            return {&M::input, E::Outline, RICEDES_FRAME};
        case Tooltip:
            return {&M::input, E::Outline, RICEDES_TOOLTIP};
        case Handle:
            return {&M::button, E::Solid, RICEDES_BUTTON};
        case MenuBarItem:
            return {&M::menuItem, E::Flat, RICEDES_ROW};
        case Button:
            break;
        }
        return {&M::button, E::Outline, RICEDES_BUTTON};
    }
    qreal radiusOf(const rice::Theme::Element *el, ricedes_family_t f, qreal w, qreal h) const
    {
        const qreal half = qMax<qreal>(0, qMin(w, h) / 2);
        if (el && el->radius >= 0)
            return qMin<qreal>(el->radius, half > 0 ? half : el->radius);
        const rice::Corners c = m_theme.rules().corners(f, QSizeF(w, h));
        switch (c.kind[0]) {
        case RICEDES_TR_CAPSULE:
            return half;
        case RICEDES_TR_ROUNDED:
            return half > 0 ? qMin(c.size[0], half) : c.size[0];
        default:
            return 0;
        }
    }
    QColor p(QPalette::ColorRole r) const
    {
        return m_theme.palette().color(QPalette::Active, r);
    }
    rice::Theme m_theme;
};

} // namespace

class RiceQuickPlugin : public QQmlExtensionPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID QQmlExtensionInterface_iid)
  public:
    void registerTypes(const char *uri) override
    {
        qmlRegisterSingletonType<Rice>(
            uri, 1, 0, "Rice", [](QQmlEngine *, QJSEngine *) { return new Rice; });
    }
};

#include "ricequick.moc"
