// SPDX-License-Identifier: GPL-3.0-or-later
#include "theme.h"

#include <rice-colors/rice-colors.h>

namespace rice
{

namespace
{

ricecol_rgba_t toRice(const QColor &c)
{
    const QRgba64 v = c.rgba64();
    return ricecol_from_rgba16(v.red(), v.green(), v.blue(), v.alpha());
}

QColor fromRice(ricecol_rgba_t c)
{
    uint32_t r, g, b, a;
    ricecol_to_rgba16(c, &r, &g, &b, &a);
    return QColor::fromRgba64(QRgba64::fromRgba64(quint16(r), quint16(g), quint16(b), quint16(a)));
}

QColor shadeRole(const QColor &c, ricecol_shade_role_t role)
{
    return fromRice(ricecol_shade_role(toRice(c), role, 0.0, RICECOL_SHADE_CHROMA));
}

QColor mixColors(const QColor &a, const QColor &b, double bias)
{
    return fromRice(ricecol_mix(toRice(a), toRice(b), bias));
}

} // namespace

// The container is the surface tinted toward Highlight; its text leans toward it too.
static const double kContainerTint = 0.22;
static const double kDividerMix = 0.4; // how much of the rule colour a divider keeps
static const double kContainerTextTint = 0.55;
static const double kTextContrast = 4.5; // WCAG AA body text

Theme::Theme(const Rules &rules) : m_rules(rules)
{
    const Rules::Colors &c = m_rules.colors;
    auto over = [&c](const char *name, const QColor &derived) {
        return c.overrides.value(QLatin1String(name), derived);
    };

    // The contrast guard: a role below its floor against the window and the base is moved toward
    // the text colour (see guardRole). Every correction is recorded in corrections().
    m_accent = guardRole("accent", c.accent, m_rules.contrast.boundary);
    m_border = guardRole(
        "border", over("border", mixColors(c.window, c.text, 0.22)), m_rules.contrast.boundary);
    m_focus = guardRole("focus", over("focus", m_accent), m_rules.contrast.boundary);

    m_container = over("container", mixColors(c.window, c.highlight, kContainerTint));
    QColor onContainer = mixColors(c.text, c.highlight, kContainerTextTint);
    if (contrast(onContainer, m_container) < kTextContrast)
        onContainer = c.text;
    if (contrast(onContainer, m_container) < kTextContrast)
        onContainer = readableOn(m_container, c.window, c.text);
    m_containerText = over("containertext", onContainer);

    auto ctl = [&c](const char *name, const QColor &derived) {
        return c.control.value(QLatin1String(name), derived);
    };
    const QColor givenPrimary = ctl("primary", c.accent);
    m_primary = guardRole("primary", givenPrimary, m_rules.contrast.boundary);
    // A changed primary is not the colour the producer derived its hover and pressed from, nor
    // the one its readable text was chosen for: both are derived again here.
    m_primaryChanged = m_primary != givenPrimary;
    m_primaryText = m_primaryChanged ? readableOn(m_primary, c.window, c.text)
                                     : ctl("primaryText", readableOn(m_primary, c.window, c.text));
    if (m_rules.selection.solid && !c.explicitSelection) {
        // Selection Mode=solid: a selected item is the primary fill.
        m_container = m_primary;
        m_containerText = m_primaryText;
    }
    m_current = ctl("current", c.shell.positive);
    m_currentContainer =
        ctl("currentContainer", mixColors(c.window, c.shell.positive, kContainerTint));
    QColor onCurrent = mixColors(c.text, c.shell.positive, kContainerTextTint);
    if (contrast(onCurrent, m_currentContainer) < kTextContrast)
        onCurrent = readableOn(m_currentContainer, c.window, c.text);
    m_currentText = ctl("currentText", onCurrent);

    QPalette p;
    p.setColor(QPalette::Window, c.window);
    p.setColor(QPalette::WindowText, c.windowText);
    p.setColor(QPalette::Base, c.base);
    p.setColor(QPalette::AlternateBase, c.alternateBase);
    p.setColor(QPalette::Text, c.text);
    p.setColor(QPalette::Button, c.button);
    p.setColor(QPalette::ButtonText, c.buttonText);
    p.setColor(QPalette::BrightText, c.windowText);
    p.setColor(QPalette::Highlight, m_container);
    p.setColor(QPalette::HighlightedText, m_containerText);
    p.setColor(QPalette::Link, c.link);
    p.setColor(QPalette::LinkVisited, role("visited", mixColors(c.link, c.text, 0.4)));
    p.setColor(QPalette::ToolTipBase, c.toolTipBase);
    p.setColor(QPalette::ToolTipText, c.toolTipText);
    p.setColor(QPalette::Accent, m_accent);
    p.setColor(QPalette::Light, over("light", shadeRole(c.window, RICECOL_SHADE_LIGHT)));
    p.setColor(QPalette::Midlight, over("midlight", shadeRole(c.window, RICECOL_SHADE_MIDLIGHT)));
    p.setColor(QPalette::Mid, over("mid", shadeRole(c.window, RICECOL_SHADE_MID)));
    p.setColor(QPalette::Dark, over("dark", shadeRole(c.window, RICECOL_SHADE_DARK)));
    p.setColor(QPalette::Shadow, over("shadow", shadeRole(c.window, RICECOL_SHADE_SHADOW)));
    m_muted = guardRole(
        "muted", over("placeholdertext", mixColors(c.base, c.text, 0.5)), m_rules.contrast.text);
    p.setColor(QPalette::PlaceholderText, m_muted);

    // Active and Inactive share the colors above (KDE's inactive effect is off by default).
    for (int r = 0; r < QPalette::NColorRoles; ++r)
        p.setBrush(QPalette::Inactive,
                   QPalette::ColorRole(r),
                   p.brush(QPalette::Active, QPalette::ColorRole(r)));

    // Disabled: a disabled container reads as the text colour at DisabledContainer over the
    // window, disabled content as the text colour at DisabledContent over it. The window and
    // the lines drawn from it (Light..Shadow) keep their colour: only a control dims.
    static const QPalette::ColorRole fills[] = {
        QPalette::Base, QPalette::AlternateBase, QPalette::Button};
    static const QPalette::ColorRole texts[] = {QPalette::WindowText,
                                                QPalette::Text,
                                                QPalette::ButtonText,
                                                QPalette::HighlightedText,
                                                QPalette::ToolTipText,
                                                QPalette::BrightText,
                                                QPalette::Link,
                                                QPalette::LinkVisited,
                                                QPalette::PlaceholderText};
    for (int r = 0; r < QPalette::NColorRoles; ++r)
        p.setBrush(QPalette::Disabled,
                   QPalette::ColorRole(r),
                   p.brush(QPalette::Active, QPalette::ColorRole(r)));
    for (QPalette::ColorRole role : fills)
        p.setColor(QPalette::Disabled, role, disabledFill());
    for (QPalette::ColorRole role : texts)
        p.setColor(QPalette::Disabled, role, disabledText(p.color(QPalette::Active, role)));
    p.setColor(QPalette::Disabled, QPalette::Accent, disabledFill());
    m_palette = p;
    resolveElements();
}

void Theme::resolveElements()
{
    const bool enforce = m_rules.contrast.enforce;
    for (const Rules::Element &e : m_rules.elements) {
        Element r;
        r.radius = e.radius;
        r.borderWidth = e.borderWidth;
        r.padX = e.padX;
        r.padY = e.padY;
        r.minHeight = e.minHeight;
        r.emphasis = e.emphasis;
        if (!e.fill.isEmpty())
            r.fill = paintColor(e.fill);
        if (!e.text.isEmpty())
            r.text = paintColor(e.text);
        if (!e.border.isEmpty())
            r.border = paintColor(e.border);
        // Only a pair with both sides opaque is checked: a transparent side resolves later.
        if (r.fill.isValid() && r.text.isValid() && r.fill.alpha() == 255 &&
            r.text.alpha() == 255) {
            const double was = contrast(r.text, r.fill);
            if (was < m_rules.contrast.text) {
                m_corrections.append(
                    QStringLiteral("[Element.%1] Text %2: %3:1 on its Fill is below %4:1%5")
                        .arg(e.id,
                             enforce ? QStringLiteral("replaced") : QStringLiteral("fails"),
                             QString::number(was, 'f', 2),
                             QString::number(m_rules.contrast.text, 'f', 2),
                             enforce ? QString() : QStringLiteral(" (Enforce=false, left as is)")));
                if (enforce)
                    r.text = readableOn(r.fill, m_rules.colors.window, m_rules.colors.text);
            }
        }
        if (r.border.isValid() && r.border.alpha() == 255) {
            const QByteArray nm = QStringLiteral("[Element.%1] Border").arg(e.id).toUtf8();
            r.border = guardRole(nm.constData(), r.border, m_rules.contrast.boundary);
        }
        m_elements.insert(e.id, r);
    }
}

QColor Theme::guardRole(const char *name, const QColor &c, double floor)
{
    const QColor &window = m_rules.colors.window;
    const QColor &base = m_rules.colors.base;
    auto worst = [&](const QColor &x) { return qMin(contrast(x, window), contrast(x, base)); };
    const double was = worst(c);
    if (was >= floor)
        return c;
    const bool enforce = m_rules.contrast.enforce;
    QColor out = c;
    for (int step = 1; step <= 50 && worst(out) < floor; ++step)
        out = mixColors(c, m_rules.colors.text, step * 0.02);
    m_corrections.append(
        QStringLiteral("%1 %2: %3:1 is below %4:1%5")
            .arg(QLatin1String(name),
                 enforce ? QStringLiteral("raised") : QStringLiteral("fails"),
                 QString::number(was, 'f', 2),
                 QString::number(floor, 'f', 2),
                 enforce ? QString() : QStringLiteral(" (Enforce=false, left as is)")));
    return enforce ? out : c;
}

QColor Theme::paintColor(const QString &spec) const
{
    if (spec == QLatin1String("transparent"))
        return Qt::transparent;
    if (spec.startsWith(QLatin1Char('#')))
        return Ini::toColor(spec).value_or(QColor());
    if (!spec.startsWith(QLatin1Char('@')))
        return QColor();
    const QString name = spec.mid(1);
    const Rules::Colors &c = m_rules.colors;
    // The same definitions as the gtk engines' CSS roles (rice-gtk4 css.c colors()).
    if (name == QLatin1String("window"))
        return c.window;
    if (name == QLatin1String("text"))
        return c.text;
    if (name == QLatin1String("base"))
        return c.base;
    if (name == QLatin1String("button"))
        return c.button;
    if (name == QLatin1String("elevated"))
        return c.shell.elevated.isValid() ? c.shell.elevated : c.button;
    if (name == QLatin1String("accent") || name == QLatin1String("info"))
        return m_accent;
    if (name == QLatin1String("border"))
        return m_border;
    if (name == QLatin1String("focus"))
        return m_focus;
    if (name == QLatin1String("muted"))
        return m_muted;
    if (name == QLatin1String("container") || name == QLatin1String("selection"))
        return m_container;
    if (name == QLatin1String("container_text") || name == QLatin1String("selection_text"))
        return m_containerText;
    if (name == QLatin1String("primary"))
        return m_primary;
    if (name == QLatin1String("primary_text"))
        return m_primaryText;
    if (name == QLatin1String("positive"))
        return c.shell.positive;
    if (name == QLatin1String("warning"))
        return c.shell.warning;
    if (name == QLatin1String("negative"))
        return c.shell.negative;
    if (name == QLatin1String("track"))
        return role("track", mixColors(c.window, c.text, 0.14));
    if (name == QLatin1String("thumb"))
        return thumb(0);
    if (name == QLatin1String("border_subtle"))
        return role("borderSubtle", m_border);
    if (name == QLatin1String("border_rule"))
        return role("borderRule", m_border);
    return QColor();
}

QColor Theme::divider() const
{
    const QColor given = role("borderSubtle", QColor());
    if (given.isValid())
        return given;
    return mixColors(m_rules.colors.window, role("borderRule", m_border), kDividerMix);
}

QColor Theme::thumb(int level) const
{
    static const char *const roles[] = {"thumb", "thumbHover", "thumbActive"};
    static const double mix[] = {0.35, 0.50, 0.65};
    level = qBound(0, level, 2);
    const QColor given = control(roles[level]);
    if (given.isValid())
        return given;
    return mixColors(m_rules.colors.window, m_rules.colors.text, mix[level]);
}

QColor Theme::disabledStrong(const QColor &fill) const
{
    const QColor given = control("disabledStrong");
    if (given.isValid())
        return given;
    return dim(fill);
}

QColor Theme::hover(const QColor &fill) const
{
    // A mode that ignores the pointer paints the resting fill.
    if (!m_rules.state.pointerHover)
        return fill;
    if (!m_primaryChanged && fill == m_primary && control("primaryHover").isValid())
        return control("primaryHover");
    if (fill == m_container && control("containerHover").isValid())
        return control("containerHover");
    return mixColors(fill, m_rules.colors.windowText, m_rules.state.hoverLayer);
}

QColor Theme::focusWash(const QColor &fill) const
{
    return mixColors(fill, m_rules.colors.windowText, m_rules.state.focusLayer);
}

QColor Theme::pressedContainer() const
{
    return pressed(m_container);
}

QColor Theme::disabledBorder() const
{
    const QColor given = control("disabledBorder");
    if (given.isValid())
        return given;
    return dim(m_border);
}

QColor Theme::pressed(const QColor &fill) const
{
    if (!m_primaryChanged && fill == m_primary && control("primaryPressed").isValid())
        return control("primaryPressed");
    if (fill == m_container && control("containerPressed").isValid())
        return control("containerPressed");
    return mixColors(fill, m_rules.colors.windowText, m_rules.state.pressedLayer);
}

double Theme::contrast(const QColor &a, const QColor &b) const
{
    return ricecol_contrast_ratio(toRice(a), toRice(b));
}

QColor Theme::dim(const QColor &c) const
{
    return mixColors(m_rules.colors.window, c, m_rules.state.disabledContent);
}

// A state surface the producer computed (hoverSurface and the like) is the shell's surface with
// that state's wash. It is right only for a control resting on that surface: on any other fill (a
// button on `elevated`, a row on the window) the same wash is taken from the fill itself, or the
// state would be the surface's colour, not a change to the control's own.
QColor Theme::stateSurface(const char *name, const QColor &surface, const QColor &washed) const
{
    const QColor given = control(name);
    const bool onShellSurface =
        !surface.isValid() || !surface.alpha() || surface == m_rules.colors.shell.surface;
    return given.isValid() && onShellSurface ? given : washed;
}

QColor Theme::roleColor(Rules::Role role, const QColor &surface) const
{
    using R = Rules::Role;
    switch (role) {
    case R::None:
        return Qt::transparent;
    case R::Surface:
        return surface;
    case R::HoverSurface:
        return stateSurface("hoverSurface", surface, hover(surface));
    case R::FocusSurface:
        return stateSurface("focusSurface", surface, focusWash(surface));
    case R::PressedSurface:
        return stateSurface("pressedSurface", surface, pressed(surface));
    case R::Container:
    case R::CurrentContainer:
        return m_container;
    case R::ContainerHover:
        return hover(m_container);
    case R::ContainerPressed:
        return pressed(m_container);
    case R::DisabledSurface:
        return this->role("disabledSurface", disabledFill());
    case R::Primary:
    case R::Current:
        return m_primary;
    case R::PrimaryHover:
    case R::PrimaryFocus:
        return hover(m_primary);
    case R::PrimaryPressed:
        return pressed(m_primary);
    case R::Text:
        return m_rules.colors.text;
    case R::Muted:
        return m_muted;
    case R::ContainerText:
    case R::CurrentText:
        return m_containerText;
    case R::DisabledText:
        return disabledText(m_rules.colors.text);
    case R::PrimaryText:
        return m_primaryText;
    case R::Outline:
        return m_border;
    case R::Focus:
        return m_focus;
    case R::Hover:
        return mixColors(m_border, m_rules.colors.text, 2 * m_rules.state.hoverLayer);
    case R::DisabledBorder:
        return disabledBorder();
    case R::HoverText: {
        const QColor given = control("hoverText");
        return given.isValid() ? given : m_rules.colors.text;
    }
    case R::Unset:
    case R::Count:
        break;
    }
    return QColor();
}

QColor Theme::slot(Rules::Emphasis e, Rules::Slot s, const QColor &surface) const
{
    if (e < Rules::Emphasis::Outline)
        return QColor();
    const Rules::Role r = m_rules.paint.role[int(e) - int(Rules::Emphasis::Outline)][s];
    return r == Rules::Role::Unset ? QColor() : roleColor(r, surface);
}

QColor Theme::disabledFill() const
{
    return mixColors(m_rules.colors.window, m_rules.colors.text, m_rules.state.disabledContainer);
}

QColor Theme::disabledText(const QColor &text) const
{
    if (control("disabledText").isValid())
        return control("disabledText");
    return dim(text);
}

QColor Theme::readableOn(const QColor &fill, const QColor &dark, const QColor &light) const
{
    const double a = ricecol_contrast_ratio(toRice(fill), toRice(dark));
    const double b = ricecol_contrast_ratio(toRice(fill), toRice(light));
    return a >= b ? dark : light;
}

} // namespace rice
