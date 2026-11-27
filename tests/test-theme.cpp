// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest>

#include "look.h"
#include "theme.h"

using rice::Rules;
using rice::Theme;

class TestTheme : public QObject
{
    Q_OBJECT
  private slots:
    void baseRolesComeFromRules()
    {
        Rules r = Rules::defaults();
        r.colors.window = QColor(0x20, 0x30, 0x40);
        const Theme t(r);
        QCOMPARE(t.palette().color(QPalette::Active, QPalette::Window), r.colors.window);
        QCOMPARE(t.palette().color(QPalette::Inactive, QPalette::Window), r.colors.window);
        QCOMPARE(t.palette().color(QPalette::Active, QPalette::Accent), r.colors.accent);
    }
    void derivedRolesOrderLightToDark()
    {
        const Theme t(Rules::defaults());
        const QPalette &p = t.palette();
        const qreal window = p.color(QPalette::Active, QPalette::Window).lightnessF();
        QVERIFY(p.color(QPalette::Active, QPalette::Light).lightnessF() >=
                p.color(QPalette::Active, QPalette::Midlight).lightnessF());
        QVERIFY(p.color(QPalette::Active, QPalette::Midlight).lightnessF() >= window);
        QVERIFY(p.color(QPalette::Active, QPalette::Dark).lightnessF() <= window);
        QVERIFY(p.color(QPalette::Active, QPalette::Shadow).lightnessF() <=
                p.color(QPalette::Active, QPalette::Dark).lightnessF());
    }
    void overridesWin()
    {
        Rules r = Rules::defaults();
        // Border and focus pass the contrast floor on the default dark window, so they win as
        // given.
        r.colors.overrides.insert("border", QColor("#aabbcc"));
        r.colors.overrides.insert("focus", QColor("#ddeeff"));
        r.colors.overrides.insert("dark", QColor(7, 8, 9));
        const Theme t(r);
        QCOMPARE(t.border(), QColor("#aabbcc"));
        QCOMPARE(t.focus(), QColor("#ddeeff"));
        QCOMPARE(t.palette().color(QPalette::Active, QPalette::Dark), QColor(7, 8, 9));
    }
    void defaultFocusIsAccent()
    {
        const Theme t(Rules::defaults());
        QCOMPARE(t.focus(), t.accent());
    }
    void disabledIsDimmer()
    {
        const Theme t(Rules::defaults());
        const QColor text = t.palette().color(QPalette::Active, QPalette::WindowText);
        const QColor dis = t.palette().color(QPalette::Disabled, QPalette::WindowText);
        const QColor win = t.palette().color(QPalette::Active, QPalette::Window);
        QVERIFY(qAbs(dis.lightnessF() - win.lightnessF()) <
                qAbs(text.lightnessF() - win.lightnessF()));
    }
    void hoverAndPressedWashTowardText()
    {
        const Theme t(Rules::defaults());
        const QColor fill(40, 40, 40); // darker than the default text
        QVERIFY(t.hover(fill).lightness() > fill.lightness());
        QVERIFY(t.pressed(fill).lightness() > t.hover(fill).lightness());
    }
    // The layer amounts are the shell's: hover, focus and pressed wash the same colour in
    // increasing strength by default, and a mode without pointer hover paints the resting fill.
    void stateLayersFollowTheRules()
    {
        Rules r = Rules::defaults();
        const QColor fill(40, 40, 40);
        const Theme t(r);
        QVERIFY(t.focusWash(fill).lightness() > t.hover(fill).lightness());
        QVERIFY(t.pressed(fill).lightness() > t.focusWash(fill).lightness());
        r.state.hoverLayer = 0.3;
        QVERIFY(Theme(r).hover(fill).lightness() > t.pressed(fill).lightness());
        r.state.pointerHover = false;
        QCOMPARE(Theme(r).hover(fill), fill);
        QCOMPARE(Theme(r).hover(Theme(r).container()), Theme(r).container());
    }
    // A disabled outline keeps a dim boundary: the producer's role, else a mix toward the window.
    void disabledBorderIsDimmedButVisible()
    {
        Rules r = Rules::defaults();
        const Theme t(r);
        const QColor win = r.colors.window;
        QVERIFY(t.disabledBorder() != win);
        QVERIFY(qAbs(t.disabledBorder().lightnessF() - win.lightnessF()) <
                qAbs(t.border().lightnessF() - win.lightnessF()));
        r.colors.control.insert("disabledBorder", QColor("#334455"));
        QCOMPARE(Theme(r).disabledBorder(), QColor("#334455"));
    }
    void containerIsTheSelectionColor()
    {
        const Theme t(Rules::defaults());
        QCOMPARE(t.palette().color(QPalette::Active, QPalette::Highlight), t.container());
        QCOMPARE(t.palette().color(QPalette::Active, QPalette::HighlightedText), t.containerText());
        QVERIFY(t.container() != t.palette().color(QPalette::Window));
        QVERIFY(t.contrast(t.containerText(), t.container()) >= 4.5);
    }
    void containerTextStaysReadableOnAnyHighlight()
    {
        for (const QColor &h : {QColor("#ff0000"),
                                QColor("#00ff00"),
                                QColor("#ffff00"),
                                QColor("#ffffff"),
                                QColor("#000000")}) {
            for (const QColor &w : {QColor("#101010"), QColor("#f4f4f4")}) {
                Rules r = Rules::defaults();
                r.colors.highlight = h;
                r.colors.window = w;
                r.colors.text = w.lightness() < 128 ? QColor("#eeeeee") : QColor("#111111");
                const Theme t(r);
                QVERIFY2(t.contrast(t.containerText(), t.container()) >= 4.5,
                         qPrintable(h.name() + " on " + w.name()));
            }
        }
    }
    void containerOverrideWins()
    {
        Rules r = Rules::defaults();
        r.colors.overrides.insert("container", QColor(1, 2, 3));
        QCOMPARE(Theme(r).container(), QColor(1, 2, 3));
    }
    void primaryFallsBackToAccentAndControlWins()
    {
        const Theme plain(Rules::defaults());
        QCOMPARE(plain.primary(), plain.accent());
        QVERIFY(plain.contrast(plain.primaryText(), plain.primary()) >= 4.5);
        Rules r = Rules::defaults();
        r.colors.control.insert("primary", QColor("#8899bb"));
        r.colors.control.insert("primaryHover", QColor("#99aacc"));
        r.colors.control.insert("disabledText", QColor("#555555"));
        const Theme t(r);
        QCOMPARE(t.primary(), QColor("#8899bb"));
        QCOMPARE(t.hover(QColor("#8899bb")), QColor("#99aacc"));
        QCOMPARE(t.disabledText(QColor("#ffffff")), QColor("#555555"));
    }
    // [State] DisabledContent and DisabledContainer: the text colour over the window, by amount.
    void disabledFollowsTheKnobs()
    {
        Rules r = Rules::defaults();
        r.state.disabledContent = 0.5;
        r.state.disabledContainer = 0.2;
        const Theme t(r);
        const QColor win = r.colors.window, txt = r.colors.text;
        auto mix = [](const QColor &a, const QColor &b, double w) {
            return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * w,
                                    a.greenF() + (b.greenF() - a.greenF()) * w,
                                    a.blueF() + (b.blueF() - a.blueF()) * w);
        };
        auto near = [](const QColor &a, const QColor &b) {
            return qAbs(a.red() - b.red()) <= 2 && qAbs(a.green() - b.green()) <= 2 &&
                   qAbs(a.blue() - b.blue()) <= 2;
        };
        QVERIFY(near(t.disabledFill(), mix(win, txt, 0.2)));
        QVERIFY(near(t.disabledText(txt), mix(win, txt, 0.5)));
        QVERIFY(near(t.disabledBorder(), mix(win, t.border(), 0.5)));
        QVERIFY(near(t.disabledStrong(t.primary()), mix(win, t.primary(), 0.5)));
        r.state.disabledContent = 0.9;
        QVERIFY(Theme(r).disabledText(txt).lightness() > t.disabledText(txt).lightness());
    }
    // [Contrast]: a role below its floor is raised toward the text colour and recorded.
    void contrastGuardRaisesAndRecords()
    {
        Rules r = Rules::defaults();
        r.colors.overrides.insert("border", r.colors.window); // invisible: 1:1
        const Theme t(r);
        QVERIFY(t.contrast(t.border(), r.colors.window) >= r.contrast.boundary);
        QVERIFY(t.contrast(t.border(), r.colors.base) >= r.contrast.boundary);
        QVERIFY(!t.corrections().filter(QStringLiteral("border raised")).isEmpty());
        // A colour that already passes is left alone and nothing is recorded for it.
        r.colors.overrides.insert("border", QColor("#aabbcc"));
        QVERIFY(Theme(r).corrections().filter(QStringLiteral("border")).isEmpty());
    }
    void contrastEnforceFalseOnlyReports()
    {
        Rules r = Rules::defaults();
        r.contrast.enforce = false;
        r.colors.overrides.insert("border", r.colors.window);
        const Theme t(r);
        QCOMPARE(t.border(), r.colors.window);
        QVERIFY(!t.corrections().filter(QStringLiteral("border fails")).isEmpty());
    }
    void contrastFloorIsTheKnob()
    {
        Rules r = Rules::defaults();
        r.colors.overrides.insert("border", QColor("#555566"));
        r.contrast.boundary = 1.0;
        QCOMPARE(Theme(r).border(), QColor("#555566")); // no floor to miss
        r.contrast.boundary = 7.0;
        const Theme t(r);
        QVERIFY(t.contrast(t.border(), r.colors.window) >= 7.0);
    }
    // A primary the guard changed is no longer the colour the producer derived its text, hover
    // and pressed from: those are derived again.
    void changedPrimaryIsDerivedAgain()
    {
        Rules r = Rules::defaults();
        r.colors.control.insert("primary", r.colors.window);
        r.colors.control.insert("primaryText", QColor("#123456"));
        r.colors.control.insert("primaryHover", QColor("#654321"));
        const Theme t(r);
        QVERIFY(t.primary() != r.colors.window);
        QVERIFY(t.primaryText() != QColor("#123456"));
        // The better of window and text on the new fill (a mid-tone may not reach 4.5:1).
        QCOMPARE(t.primaryText(), t.readableOn(t.primary(), r.colors.window, r.colors.text));
        QVERIFY(t.hover(t.primary()) != QColor("#654321"));
    }
    void selectionSolidMakesTheContainerThePrimary()
    {
        Rules r = Rules::defaults();
        r.selection.solid = true;
        const Theme t(r);
        QCOMPARE(t.container(), t.primary());
        QCOMPARE(t.containerText(), t.primaryText());
        QCOMPARE(t.palette().color(QPalette::Active, QPalette::Highlight), t.primary());
    }
    void readableOnPicksBetterContrast()
    {
        const Theme t(Rules::defaults());
        const QColor dark(0, 0, 0), light(255, 255, 255);
        QCOMPARE(t.readableOn(QColor(250, 250, 250), dark, light), dark);
        QCOMPARE(t.readableOn(QColor(10, 10, 10), dark, light), light);
    }
    // Each role name of the producer's profile is a colour of the engine, not a literal.
    void profileRolesResolveToTheEnginesColours()
    {
        const Theme t(Rules::defaults());
        using R = Rules::Role;
        const QColor surface(0x28, 0x2a, 0x36);
        QCOMPARE(t.roleColor(R::None, surface).alpha(), 0);
        QCOMPARE(t.roleColor(R::Surface, surface), surface);
        QCOMPARE(t.roleColor(R::HoverSurface, surface), t.hover(surface));
        QCOMPARE(t.roleColor(R::PressedSurface, surface), t.pressed(surface));
        QCOMPARE(t.roleColor(R::Container, surface), t.container());
        QCOMPARE(t.roleColor(R::ContainerHover, surface), t.hover(t.container()));
        QCOMPARE(t.roleColor(R::ContainerPressed, surface), t.pressed(t.container()));
        QCOMPARE(t.roleColor(R::Primary, surface), t.primary());
        QCOMPARE(t.roleColor(R::PrimaryHover, surface), t.hover(t.primary()));
        QCOMPARE(t.roleColor(R::PrimaryPressed, surface), t.pressed(t.primary()));
        QCOMPARE(t.roleColor(R::PrimaryText, surface), t.primaryText());
        QCOMPARE(t.roleColor(R::ContainerText, surface), t.containerText());
        QCOMPARE(t.roleColor(R::Outline, surface), t.border());
        QCOMPARE(t.roleColor(R::Focus, surface), t.focus());
        QCOMPARE(t.roleColor(R::DisabledBorder, surface), t.disabledBorder());
        QCOMPARE(t.roleColor(R::DisabledSurface, surface), t.disabledFill());
        // Hover: the boundary moved toward the text by twice the hover layer.
        QVERIFY(t.roleColor(R::Hover, surface) != t.border());
        QVERIFY(t.roleColor(R::Unset, surface) == QColor());
        // Focus and hover are two layers over the surface: the focus one is its own amount.
        QCOMPARE(t.roleColor(R::FocusSurface, surface), t.focusWash(surface));
        QCOMPARE(t.roleColor(R::HoverSurface, surface), t.hover(surface));
    }
    // A slot is the profile's role for that emphasis only; unset stays invalid so the caller
    // keeps its own look, and a producer's [Control] role beats the engine's derivation.
    void slotsAreReadPerEmphasis()
    {
        Rules r = Rules::defaults();
        r.paint.role[0][Rules::HoverBorder] = Rules::Role::Primary;
        r.paint.role[2][Rules::HoverBorder] = Rules::Role::Text;
        r.colors.control.insert(QStringLiteral("hoverSurface"), QColor(1, 2, 3));
        r.paint.role[1][Rules::PressedFill] = Rules::Role::HoverSurface;
        const QColor s(0x10, 0x20, 0x30);
        r.colors.shell.surface = s;
        const Theme t(r);
        QCOMPARE(t.slot(Rules::Emphasis::Outline, Rules::HoverBorder, s), t.primary());
        QCOMPARE(t.slot(Rules::Emphasis::Solid, Rules::HoverBorder, s), r.colors.text);
        QVERIFY(!t.slot(Rules::Emphasis::Flat, Rules::HoverBorder, s).isValid());
        QVERIFY(!t.slot(Rules::Emphasis::Outline, Rules::RestBorder, s).isValid());
        QVERIFY(!t.slot(Rules::Emphasis::Default, Rules::HoverBorder, s).isValid());
        // The producer's state surface is the shell surface plus a wash: it is the answer on that
        // surface, and a control on any other fill gets the same wash of its own fill.
        QCOMPARE(t.slot(Rules::Emphasis::Flat, Rules::PressedFill, s), QColor(1, 2, 3));
        const QColor elevated(0x30, 0x40, 0x50);
        QCOMPARE(t.slot(Rules::Emphasis::Flat, Rules::PressedFill, elevated), t.hover(elevated));
        QVERIFY(t.slot(Rules::Emphasis::Flat, Rules::PressedFill, elevated) != QColor(1, 2, 3));
    }
    // Qt marks a line edit State_Sunken for its frame; that is not a press. A field keeps its
    // fill when the profile gives a pressed fill, as the shell's input does.
    void fieldIsNeverPressed()
    {
        Rules r = Rules::defaults();
        r.paint.role[0][Rules::PressedFill] = Rules::Role::ContainerPressed;
        const Theme t(r);
        const QColor base(0x17, 0x1d, 0x1b), edge(0x89, 0x93, 0x8f);
        rice::ControlState st;
        st.sunken = true;
        const rice::ElementLook sunken{t, nullptr, st};
        QCOMPARE(sunken.field(base, edge, Rules::Emphasis::Outline).fill, base);
        // A button still takes it: pressed is pressed.
        QVERIFY(
            sunken.control(base, edge, Rules::Emphasis::Outline, Rules::Emphasis::Outline, false)
                .fill != base);
    }
    // The shell's states, one by one, on an outline control: a given select fill is lifted by
    // hover (not by focus), and the label is hoverText hovered, containerText pressed or chosen.
    void stateLooksFollowTheShell()
    {
        Rules r = Rules::defaults();
        r.paint.role[0][Rules::SelectFill] = Rules::Role::Container;
        r.colors.control.insert(QStringLiteral("hoverText"), QColor(250, 0, 250));
        const Theme t(r);
        const QColor own(0x20, 0x30, 0x40), ink(9, 9, 9),
            face = t.palette().color(QPalette::Button);
        const auto look = [&](rice::ControlState st) { return rice::ElementLook{t, nullptr, st}; };
        const Rules::Emphasis o = Rules::Emphasis::Outline;
        rice::ControlState on;
        on.on = true;
        const QColor rest = look(on).control(own, own, o, o, true).fill;
        QCOMPARE(rest, t.container());
        rice::ControlState hot = on;
        hot.hover = true;
        QCOMPARE(look(hot).control(own, own, o, o, true).fill, t.hover(t.container()));
        QCOMPARE(look(rice::ControlState{}).text(ink, o, o, false, face), ink);
        rice::ControlState over;
        over.hover = true;
        QCOMPARE(look(over).text(ink, o, o, false, face), QColor(250, 0, 250));
        over.focus = true; // focus beats hover
        QCOMPARE(look(over).text(ink, o, o, false, face), ink);
        rice::ControlState down;
        down.sunken = true;
        QCOMPARE(look(down).text(ink, o, o, false, face), t.containerText());
        QCOMPARE(look(on).text(ink, o, o, true, face), t.containerText());
        // The producer's text and fill slots per state beat the engine's own.
        Rules g = Rules::defaults();
        g.paint.role[0][Rules::HoverText] = Rules::Role::Primary;
        g.paint.role[0][Rules::FocusText] = Rules::Role::Muted;
        g.paint.role[0][Rules::PressedText] = Rules::Role::Text;
        g.paint.role[0][Rules::HoverFill] = Rules::Role::Container;
        g.paint.role[0][Rules::FocusFill] = Rules::Role::Primary;
        const Theme gt(g);
        rice::ControlState h, f, d;
        h.hover = true;
        f.focus = true;
        d.sunken = true;
        const auto lk = [&](rice::ControlState st) { return rice::ElementLook{gt, nullptr, st}; };
        QCOMPARE(lk(h).text(ink, o, o, false, face), gt.primary());
        QCOMPARE(lk(f).text(ink, o, o, false, face), gt.muted());
        QCOMPARE(lk(d).text(ink, o, o, false, face), g.colors.text);
        QCOMPARE(lk(h).control(own, own, o, o, false).fill, gt.container());
        QCOMPARE(lk(f).control(own, own, o, o, false).fill, gt.primary());
        // A field or an indicator moves its boundary only: the fill slots do not wash it.
        QCOMPARE(lk(h).field(own, own, o).fill, own);
        QCOMPARE(lk(f).field(own, own, o).fill, own);
        r.state.pointerHover = false; // a keyboard-first mode never hovers
        const Theme still(r);
        QCOMPARE((rice::ElementLook{still, nullptr, over}.text(ink, o, o, false, face)), ink);
    }
};

QTEST_MAIN(TestTheme)
#include "test-theme.moc"
