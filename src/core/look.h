// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// What a control looks like in a state, from the producer's profile: shared by the widget painters
// and the Quick Controls style, so both toolkits draw one model. No toolkit types here.
#include <QColor>

#include "theme.h"

namespace rice
{

// What the control is doing. `hover` is the pointer being over it; whether that counts is
// [State] PointerHover. `focus` is focus that is to be seen (the caller applies [Focus] Visible).
struct ControlState {
    bool enabled = true, hover = false, sunken = false, on = false, focus = false;
};

// A fill and a border.
struct Look {
    QColor fill, border;
};

struct ElementLook {
    const Theme &theme;
    // The [Element.<id>] override of the element being drawn (null: none).
    const Theme::Element *el = nullptr;
    ControlState state;

    bool enabled() const
    {
        return state.enabled;
    }
    // A mode that ignores the pointer (keyboard first) never reports hover.
    bool hover() const
    {
        return state.hover && theme.rules().state.pointerHover;
    }
    bool sunken() const
    {
        return state.sunken;
    }
    bool on() const
    {
        return state.on;
    }
    bool focus() const
    {
        return state.focus;
    }
    int borderWidth() const
    {
        return el && el->borderWidth >= 0 ? el->borderWidth : theme.rules().shape.borderWidth;
    }
    // The resting look of the element: its own Emphasis, else the family's [Emphasis], moves
    // the engine's own look (`rest`) to an outlined, flat or solid one; a given Fill, Border or
    // Text replaces what is left. States are layered over it as they always are.
    Rules::Emphasis emphasis(Rules::Emphasis family) const
    {
        return el && el->emphasis != Rules::Emphasis::Default ? el->emphasis : family;
    }
    QColor restFill(const QColor &rest, Rules::Emphasis family = Rules::Emphasis::Default) const
    {
        if (el && el->fill.isValid())
            return el->fill;
        switch (emphasis(family)) {
        case Rules::Emphasis::Flat:
            return Qt::transparent;
        case Rules::Emphasis::Solid:
            return theme.primary();
        default:
            return rest;
        }
    }
    // The emphasis the family really rests as: its own, else the one the engine gives the family.
    Rules::Emphasis effective(Rules::Emphasis family, Rules::Emphasis dflt) const
    {
        const Rules::Emphasis e = emphasis(family);
        return e == Rules::Emphasis::Default ? dflt : e;
    }
    QColor restBorder(const QColor &rest,
                      Rules::Emphasis family = Rules::Emphasis::Default,
                      Rules::Emphasis dflt = Rules::Emphasis::Outline) const
    {
        if (el && el->border.isValid())
            return el->border;
        const QColor given = theme.slot(effective(family, dflt), Rules::RestBorder, rest);
        if (given.isValid())
            return given;
        switch (emphasis(family)) {
        case Rules::Emphasis::Outline:
            return theme.border();
        case Rules::Emphasis::Flat:
            return Qt::transparent;
        case Rules::Emphasis::Solid:
            return theme.primary();
        default:
            return rest;
        }
    }
    // The boundary of a selected control the profile gives no slot for: the primary colour under
    // [Selection] Boundary, else the control's own. A solid control is the primary already.
    QColor selectedEdge(Rules::Emphasis e, const QColor &own) const
    {
        return theme.rules().selection.boundary && e != Rules::Emphasis::Solid ? theme.primary()
                                                                               : own;
    }
    // The producer's [Control.<emphasis>] slots for this state laid over the engine's own look.
    // `own` is what the engine paints; a slot the profile leaves unset keeps it. `selected` is a
    // checked, default or current control; `surface` is the fill the emphasis rests on. The
    // resting border is read by restBorder(); keyboard focus keeps its colour.
    // `washes` false keeps the engine's fill under hover and focus (a field or an indicator
    // moves its boundary only).
    Look profile(Look own,
                 Rules::Emphasis family,
                 Rules::Emphasis dflt,
                 bool selected,
                 const QColor &surface,
                 bool washes = true) const
    {
        const Rules::Emphasis e = effective(family, dflt);
        const auto pick = [&](Rules::Slot slot, const QColor &keep) {
            const QColor c = theme.slot(e, slot, surface);
            return c.isValid() ? c : keep;
        };
        if (!enabled()) {
            own.fill = pick(Rules::DisabledFill, own.fill);
            own.border = pick(Rules::DisabledBorder, own.border);
        } else if (sunken()) {
            own.fill = pick(Rules::PressedFill, own.fill);
            own.border = focus() ? own.border : pick(Rules::PressedBorder, own.border);
        } else if (selected) {
            // A given select fill replaces the engine's, which hover had lifted; the family's
            // hoverLift lifts it again (every family but solid, whose fill is its own state).
            const QColor given = theme.slot(e, Rules::SelectFill, surface);
            if (given.isValid())
                own.fill = hover() && e != Rules::Emphasis::Solid ? theme.hover(given) : given;
            own.border =
                focus() ? own.border : pick(Rules::SelectBorder, selectedEdge(e, own.border));
        } else if (focus()) {
            if (washes)
                own.fill = pick(Rules::FocusFill, own.fill);
        } else if (hover()) {
            if (washes)
                own.fill = pick(Rules::HoverFill, own.fill);
            own.border = pick(Rules::HoverBorder, own.border);
        }
        return own;
    }
    // The text a selected control takes from the profile's SelectText slot; invalid: unset.
    QColor selectText(Rules::Emphasis family, Rules::Emphasis dflt, const QColor &surface) const
    {
        return theme.slot(effective(family, dflt), Rules::SelectText, surface);
    }
    // The fill of an outline or flat control, in the shell's precedence: disabled, pressed
    // (the deepened tonal container), selected (the container, lifted by hover), focused (a
    // wash), hovered (a wash). `rest` is the fill at rest; `selected` is a checked or default
    // control, which is the container itself.
    QColor surfaceFill(const QColor &rest, bool selected = false) const
    {
        if (!enabled())
            return theme.disabledFill();
        if (sunken())
            return theme.pressedContainer();
        if (selected)
            return hover() ? theme.hover(theme.container()) : theme.container();
        if (focus())
            return theme.focusWash(rest);
        if (hover())
            return theme.hover(rest);
        return rest;
    }
    // The boundary of an outline control: the focus colour while focused, dimmed when disabled,
    // else `rest`.
    QColor boundary(const QColor &rest) const
    {
        if (!enabled())
            return rest.alpha() ? theme.disabledBorder() : rest; // no boundary: none to dim
        return focus() ? theme.focus() : rest;
    }

    // Fill of a solid (filled primary) control: disabled, pressed, hovered.
    QColor stateFill(QColor fill) const
    {
        if (!enabled())
            return theme.disabledFill();
        if (sunken())
            return theme.pressed(fill);
        if (hover())
            return theme.hover(fill);
        return fill;
    }

    // The look of a button-like control: its own fill and boundary, moved by the family's
    // emphasis, an [Element] override and the producer's slots for the state. A selected control
    // (checked, default, current) is the tonal container; a solid one is its primary fill in
    // every state. `surface` is what a fill-less control sits on (the wash base).
    Look control(const QColor &ownFill,
                 const QColor &ownBorder,
                 Rules::Emphasis family,
                 Rules::Emphasis dflt,
                 bool selected,
                 const QColor &surface = QColor()) const
    {
        const QColor rest = restFill(ownFill, family);
        const QColor edge = boundary(restBorder(ownBorder, family, dflt));
        // A control that rests without a fill is washed over `surface`, when the caller knows it.
        const QColor base = !rest.alpha() && surface.isValid() ? surface : rest;
        const QColor fill = effective(family, dflt) == Rules::Emphasis::Solid
                                ? stateFill(rest)
                                : surfaceFill(base, selected);
        return profile({fill, edge}, family, dflt, selected, base);
    }
    // The label colour that goes with control(), by the shell's spec for each state: disabled
    // text; solid's primaryText in every state; pressed, the container's text; selected (checked,
    // default, current), the profile's SelectText else the container's text; hovered (and not
    // focused), hoverText; else the element's own Text, else `own`. A given [Element] Text is
    // the label at rest and hovered; pressed and selected paint the container, so its text wins.
    QColor text(const QColor &own,
                Rules::Emphasis family,
                Rules::Emphasis dflt,
                bool selected,
                const QColor &surface) const
    {
        if (!enabled())
            return theme.disabledText(own);
        const QColor given = el && el->text.isValid() ? el->text : QColor();
        if (effective(family, dflt) == Rules::Emphasis::Solid)
            return given.isValid() ? given : theme.primaryText();
        const Rules::Emphasis e = effective(family, dflt);
        const auto slot = [&](Rules::Slot sl) { return theme.slot(e, sl, surface); };
        const auto pick = [&](Rules::Slot sl, const QColor &keep) {
            const QColor c = slot(sl);
            return c.isValid() ? c : keep;
        };
        if (sunken())
            return pick(Rules::PressedText, theme.containerText());
        if (selected)
            return pick(Rules::SelectText, theme.containerText());
        if (given.isValid())
            return given;
        if (focus())
            return pick(Rules::FocusText, own);
        if (hover())
            return pick(Rules::HoverText,
                        theme.control("hoverText").isValid() ? theme.control("hoverText") : own);
        return own;
    }

    // The look of a text field: the base fill (the disabled fill when off), the boundary of its
    // family, and the producer's slots. Hover and focus move the boundary only; the fill stays.
    Look field(const QColor &ownFill, const QColor &ownBorder, Rules::Emphasis family) const
    {
        // A field is never pressed. Qt marks a line edit sunken for its frame (State_Sunken), which
        // says how the frame is drawn, not that the pointer holds it down: look at it unpressed.
        ElementLook unpressed{theme, el, state};
        unpressed.state.sunken = false;
        const QColor border = unpressed.boundary(unpressed.restBorder(ownBorder, family));
        const QColor fill =
            enabled() ? unpressed.restFill(ownFill, family) : unpressed.theme.disabledFill();
        return unpressed.profile(
            {fill, border}, family, Rules::Emphasis::Outline, false, ownFill, false);
    }
    // The look of a check or radio indicator: off is `off` with the family's boundary, on is the
    // primary fill with a boundary of its own colour. Focus shows in the boundary; the producer's
    // hover, pressed and disabled border slots lay over it. The fill stays the engine's.
    Look indicator(const QColor &off, bool checked, Rules::Emphasis family) const
    {
        QColor fill = stateFill(checked ? theme.primary() : off);
        if (checked && !enabled())
            fill = theme.disabledStrong(theme.primary());
        if (enabled() && focus())
            return {fill, theme.focus()};
        const QColor own =
            checked ? fill : restBorder(theme.border(), family, Rules::Emphasis::Outline);
        const QColor edge =
            profile({fill, own}, family, Rules::Emphasis::Outline, false, off, false).border;
        // An empty box has to be seen: where the producer rests controls without a border, an
        // unchecked indicator still keeps its boundary (dimmed when disabled).
        if (!checked && !edge.alpha())
            return {fill, enabled() ? theme.border() : theme.disabledBorder()};
        return {fill, edge};
    }
    // The edge of a floating surface (a menu, a tip): it has to part from whatever lies behind
    // it, so it keeps a boundary where controls rest without one.
    QColor floatEdge() const
    {
        const QColor e = restBorder(theme.border());
        return e.alpha() ? e : theme.border();
    }
    // The ink of the mark on an indicator: primaryText on the primary fill, else what reads best.
    QColor
    mark(const Look &indicatorLook, bool checked, const QColor &window, const QColor &text) const
    {
        if (checked && enabled() && indicatorLook.fill == stateFill(theme.primary()))
            return theme.primaryText();
        return theme.readableOn(indicatorLook.fill, window, text);
    }

    // The look of a thumb or handle (slider, dial, scroll thumb): always a filled part. An
    // [Element] Fill replaces its own fill; disabled, pressed and hover move it. The ring is the
    // surface colour, or the focus colour while it has keyboard focus.
    Look handle(const QColor &ownFill, const QColor &ring) const
    {
        const QColor fill = el && el->fill.isValid() ? el->fill : ownFill;
        return {stateFill(fill), enabled() && focus() ? theme.focus() : ring};
    }
};

} // namespace rice
