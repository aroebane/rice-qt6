// Palette and state colors from Rules, derived with rice-colors.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QColor>
#include <QPalette>

#include "rules.h"

namespace rice
{

class Theme
{
  public:
    explicit Theme(const Rules &rules);

    const Rules &rules() const
    {
        return m_rules;
    }
    // All groups filled: Active, Inactive (same as Active) and Disabled.
    const QPalette &palette() const
    {
        return m_palette;
    }

    // The accent after the contrast guard.
    QColor accent() const
    {
        return m_accent;
    }
    // Muted text (the placeholder) after the contrast guard.
    QColor muted() const
    {
        return m_muted;
    }
    // What the contrast guard changed or could not change, one line each ([Contrast] floors).
    const QStringList &corrections() const
    {
        return m_corrections;
    }
    // Filled primary action and its content; the committed item (positive hue).
    // From [Control] when the producer gave them, else derived here.
    QColor primary() const
    {
        return m_primary;
    }
    QColor primaryText() const
    {
        return m_primaryText;
    }
    QColor current() const
    {
        return m_current;
    }
    QColor currentContainer() const
    {
        return m_currentContainer;
    }
    QColor currentText() const
    {
        return m_currentText;
    }
    // Scroll bar thumb: text mixed over the window, 35% at rest, 50% hovered, 65% pressed
    // (the same as rice-gtk3 and rice-gtk4). level is 0, 1 or 2. A [Control] thumb,
    // thumbHover or thumbActive role wins.
    QColor thumb(int level) const;
    // A filled control (a checked box, a slider's filled part, a progress bar) when disabled:
    // the fill at [State] DisabledContent over the window, so it reads as inactive. A [Control]
    // disabledStrong role wins.
    QColor disabledStrong(const QColor &fill) const;
    QColor border() const
    {
        return m_border;
    }
    // A line that divides without competing with the content (a group box frame, a table grid):
    // the [Control] borderSubtle role, else the rule colour softened toward the window.
    QColor divider() const;
    QColor focus() const
    {
        return m_focus;
    }

    // State layers: text washed over the fill (hover 8%, pressed 14%).
    // Fill and text carry state; the border carries only keyboard focus.
    QColor hover(const QColor &fill) const;
    QColor pressed(const QColor &fill) const;
    // The keyboard-focus wash: the same layer as hover, with its own amount.
    QColor focusWash(const QColor &fill) const;
    // An outline or flat control pressed: the tonal container deepened (the shell's
    // containerPressed), as a selected control is the container itself.
    QColor pressedContainer() const;
    // The boundary of a disabled outline control: dimmed, still visible ([Control] disabledBorder).
    QColor disabledBorder() const;
    // The tonal container: the surface tinted toward Highlight. It is what
    // "selected", "checked" and "current" look like, with containerText on it.
    // Both are also palette Highlight and HighlightedText, so views and menus agree.
    QColor container() const
    {
        return m_container;
    }
    QColor containerText() const
    {
        return m_containerText;
    }
    double contrast(const QColor &a, const QColor &b) const;
    // The disabled state: a container is the text colour at [State] DisabledContainer over the
    // window (every disabled surface reads the same); content is the colour at DisabledContent.
    QColor disabledFill() const;
    QColor disabledText(const QColor &text) const;
    // Of dark and light, the one with the better contrast ratio on fill.
    QColor readableOn(const QColor &fill, const QColor &dark, const QColor &light) const;

    // The colour a role name of the producer's behaviour profile ([Control.<emphasis>]) has in
    // this engine, over `surface` (the fill the emphasis rests on). The producer chooses the role;
    // the colour stays the engine's own, so [Colors], the contrast guard and the amounts apply.
    QColor roleColor(Rules::Role role, const QColor &surface) const;
    // What emphasis `e` paints in slot `s` over `surface`; invalid when the profile leaves the slot
    // unset, so the caller keeps the engine's own look.
    QColor slot(Rules::Emphasis e, Rules::Slot s, const QColor &surface) const;

    // The colour of an [Element.<id>] paint: "@role" (one of Rules::paintRoles()), "transparent"
    // or "#rrggbb[aa]". Invalid for anything else.
    QColor paintColor(const QString &spec) const;

    // One [Element.<id>] override with its colours resolved and held to the contrast floors:
    // a Text below the text floor on its Fill is replaced by the readable one, a Border below the
    // boundary floor is raised (unless [Contrast] Enforce=false). Invalid colour: not given.
    struct Element {
        QColor fill, text, border;
        int radius = -1, borderWidth = -1, padX = -1, padY = -1, minHeight = -1;
        Rules::Emphasis emphasis = Rules::Emphasis::Default;
    };
    // The override for the manifest id, or null.
    const Element *element(const QString &id) const
    {
        const auto it = m_elements.constFind(id);
        return it == m_elements.constEnd() ? nullptr : &*it;
    }
    bool hasElements() const
    {
        return !m_elements.isEmpty();
    }

    // The producer's [Control] role when given, else the engine's own colour.
    QColor role(const char *name, const QColor &fallback) const
    {
        const QColor c = control(name);
        return c.isValid() ? c : fallback;
    }
    // The producer's state surface when the control rests on the shell surface, else `washed`.
    QColor stateSurface(const char *name, const QColor &surface, const QColor &washed) const;
    // An optional [Control] role from the producer; invalid when absent.
    QColor control(const char *role) const
    {
        return m_rules.colors.control.value(QLatin1String(role));
    }

  private:
    // The colour dimmed toward the window by DisabledContent.
    QColor dim(const QColor &c) const;
    // c moved toward the text colour in 2% steps until it reaches floor against the window and
    // the base; recorded in m_corrections. With [Contrast] Enforce=false c is only reported.
    QColor guardRole(const char *name, const QColor &c, double floor);

    void resolveElements();

    Rules m_rules;
    QHash<QString, Element> m_elements;
    QStringList m_corrections;
    QColor m_accent, m_muted;
    bool m_primaryChanged = false;
    QPalette m_palette;
    QColor m_border, m_focus, m_container, m_containerText;
    QColor m_primary, m_primaryText, m_current, m_currentContainer, m_currentText;
};

} // namespace rice
