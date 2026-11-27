// Every rule key of rice-qt6, with its default. The only place keys are listed.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QColor>
#include <QFont>
#include <QHash>
#include <QString>
#include <QStringList>
#include <memory>

#include "design.h"
#include "ini.h"

namespace rice
{

struct Rules {
    struct Colors {
        QColor window, windowText, base, alternateBase, text, button, buttonText;
        QColor highlight, highlightedText, link, toolTipBase, toolTipText, accent;
        // Optional overrides of derived roles, keyed by lower-case name
        // (light, midlight, mid, dark, shadow, border, focus, placeholdertext, disabledtext).
        QHash<QString, QColor> overrides;
        // The thirteen semantic roles of [Palette].
        // applyShell() maps them onto the Qt roles above; [Colors] then overrides key by key.
        struct Shell {
            QColor background, surface, surfaceVariant, elevated, text, textMuted, accent, positive,
                warning, negative, outline, focus, scrim;
            QColor selection; // optional 14th role: invalid means accent
        } shell;
        // Optional derived roles ([Control]), computed by the palette's producer with its own
        // math (primary, container, current, disabled, readable text and outline...). Absent
        // keys fall back to the engine's built-in derivation, so the engine works standalone.
        QHash<QString, QColor> control;
        bool explicitSelection = false; // [Palette] selection or [Control] selection was given
        void applyShell();
    } colors;

    struct Shape {
        double radius = 0; // sharp by default
        int borderWidth = 1;
        int focusWidth = 2;
        int focusOffset = 1;
        int spacing = 6;
        int padding = 6;
        int controlHeight = 28;
        int scrollBarWidth = 12;
        int indicatorSize = 16;
    } shape;

    // The design profile in use (null: none). Radii come from here per component family.
    struct Design {
        std::shared_ptr<ricedes_t> des;
        bool radiusSet = false; // the config names [Shape] Radius: it beats the design's radii
        QStringList downgrades; // what the design asks for that Qt 6 draws differently
    } design;
    // What family f asks for, for a box of the given size (adaptive presets read it).
    Corners corners(ricedes_family_t f, const QSizeF &box = QSizeF()) const;

    struct Style {
        bool dark = true;
    } style;

    // The state layers: the share of the text colour washed over a fill for each state. The
    // defaults are the shell's own; the palette file's [State] section carries the user's tuning.
    // pointerHover=false (a keyboard-first mode) makes every hover colour the resting one.
    struct State {
        double hoverLayer = 0.08;
        double focusLayer = 0.10;
        double pressedLayer = 0.14;
        // Disabled: content is the text colour at disabledContent over the window; a disabled
        // container is the text colour at disabledContainer over the window.
        double disabledContent = 0.38;
        double disabledContainer = 0.12;
        bool pointerHover = true;
    } state;

    // [Contrast]: the floors the engine holds its own colours to, as WCAG ratios. enforce=false
    // only reports a colour below its floor; it is never changed.
    struct Contrast {
        double text = 4.5;
        double boundary = 3.0;
        bool enforce = true;
    } contrast;

    // [Focus]: where the keyboard-focus ring sits, and when it shows.
    struct Focus {
        enum class Mode { Inset, Outer, Border } mode = Mode::Inset;
        bool always = false; // false: only after a keyboard interaction
    } focus;

    // [Selection]: a selected item is a tonal container (default) or the solid primary fill;
    // boundary draws a selected control's outline in the primary colour.
    struct Selection {
        bool solid = false;
        bool boundary = true;
    } selection;

    // [Motion]: state changes are instant when disabled, else take duration milliseconds.
    struct Motion {
        bool enabled = true;
        int duration = 80;
    } motion;

    // [Emphasis]: how a family of controls rests. Default leaves the engine's choice.
    enum class Emphasis { Default, Outline, Flat, Solid };
    struct Emphasized {
        Emphasis button = Emphasis::Default, input = Emphasis::Default, tab = Emphasis::Default,
                 row = Emphasis::Default, menuItem = Emphasis::Default;
    } emphasis;

    // [Control.outline|flat|solid]: what each emphasis paints in fourteen slots, as a role name of
    // the producer's behaviour profile. A slot left Unset keeps the engine's own look.
    enum class Role {
        Unset,
        None,
        Surface,
        HoverSurface,
        FocusSurface,
        PressedSurface,
        Container,
        ContainerHover,
        ContainerPressed,
        CurrentContainer,
        DisabledSurface,
        Primary,
        PrimaryHover,
        PrimaryFocus,
        PrimaryPressed,
        Text,
        Muted,
        ContainerText,
        CurrentText,
        DisabledText,
        PrimaryText,
        Outline,
        Focus,
        Hover,
        Current,
        DisabledBorder,
        HoverText,
        Count
    };
    enum Slot {
        RestBorder,
        HoverBorder,
        PressedFill,
        PressedBorder,
        SelectFill,
        SelectText,
        SelectBorder,
        DisabledFill,
        DisabledBorder,
        HoverText,
        FocusText,
        PressedText,
        HoverFill,
        FocusFill,
        SlotCount
    };
    struct Paint {
        Role role[3][SlotCount] = {}; // outline, flat, solid
    } paint;
    // The section, key and role names as written in the palette file.
    static const char *paintSection(Emphasis e);
    static const char *paintKey(Slot s);
    static const char *roleName(Role r);

    // [Element.<manifest id>]: the resting look of one element. Colours are a role name written
    // "@role", "transparent" or "#rrggbb[aa]" (validated here, resolved by Theme); numbers are -1
    // when unset. The id is checked against the element manifests (elements.h).
    struct Element {
        QString id;
        QString fill, text, border;
        int radius = -1, borderWidth = -1, padX = -1, padY = -1, minHeight = -1;
        Emphasis emphasis = Emphasis::Default;
    };
    QList<Element> elements; // in file order
    const Element *element(const QString &id) const;
    // The colour role names an element override may use.
    static const QStringList &paintRoles();

    struct Fonts {
        QString general, fixed, small; // empty: leave Qt's choice
    } fonts;
    // A font written either Qt's way ("Inter,10") or the design's Pango way ("Inter 10",
    // "Inter Bold 10.5": the last number is the size in points). False: not a font.
    static bool parseFont(const QString &text, QFont *out);

    struct Icons {
        QString theme; // empty: leave Qt's choice
    } icons;

    // The built-in look: used for every missing or invalid key.
    // The derived-role names [Control] accepts (the [Control] roles).
    static const QStringList &controlRoles();
    // "[Section] Key" for every key in ini that no reader uses (typos), in file order.
    static QStringList unknownKeys(const Ini &ini);
    static Rules defaults();
    // Applies the keys found in ini over the defaults. Problems go to problems.
    // configPath locates <its folder>/designs; empty: only the environment and install dirs.
    static Rules
    fromIni(const Ini &ini, QStringList *problems = nullptr, const QString &configPath = QString());
    // $RICE_QT6_CONFIG, else $XDG_CONFIG_HOME/rice/qt6.conf, else ~/.config/rice/qt6.conf.
    static QString configPath();
    // configPath() loaded. With RICE_QT6_DEBUG=1 problems are printed to stderr.
    // Palette file named by [Source] Path= (default qt6-palette.ini beside the config);
    // a relative Path resolves against the config's folder.
    static QString sourcePath(const Ini &ini, const QString &configPath);
    // Config at configPath() with the palette as base.
    static Rules load();
    static Rules loadFrom(const QString &configPath);
};

} // namespace rice
