// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest>

#include "rules.h"

using rice::Ini;
using rice::Rules;

class TestRules : public QObject
{
    Q_OBJECT
  private slots:
    void emptyIniGivesDefaults()
    {
        const Rules r = Rules::fromIni(Ini());
        const Rules d = Rules::defaults();
        QCOMPARE(r.shape.radius, d.shape.radius);
        QCOMPARE(r.colors.window, d.colors.window);
        QVERIFY(r.colors.accent.isValid());
        QCOMPARE(r.colors.overrides.value("border"), r.colors.shell.outline);
    }
    void controlRolesFromTheProducerWin()
    {
        const Rules r = Rules::fromIni(
            Ini::parse("[Control]\nprimary=#112233\nprimaryText=#ffffff\noutline=#445566\n"
                       "container=#223344\nbogus=#000000\n"));
        QCOMPARE(r.colors.control.value("primary"), QColor("#112233"));
        QVERIFY(!r.colors.control.contains("bogus"));
        QCOMPARE(r.colors.overrides.value("border"), QColor("#445566"));
        QCOMPARE(r.colors.overrides.value("container"), QColor("#223344"));
    }
    // Everything render-rice-qt6 writes is a key the engine reads: a section or key the bridge
    // emits but the engine does not know would be reported as a typo on every run.
    void bridgeOutputIsKnown()
    {
        const QString slotKeys =
            QStringLiteral("restBorder=outline\nhoverBorder=hover\n"
                           "pressedFill=containerPressed\npressedBorder=outline\n"
                           "selectFill=container\nselectText=containerText\n"
                           "selectBorder=outline\ndisabledFill=surface\n"
                           "disabledBorder=disabledBorder\n");
        const QString text =
            QStringLiteral(
                "[Palette]\nsurface=#fcf3fe\nselection=#f4c3ef\n[Theme]\nMode=light\n"
                "[Control]\nhoverSurface=#ece2ee\ntabText=#5b4e5e\n"
                "[State]\nHoverLayer=0.08\nFocusLayer=0.1\nPressedLayer=0.14\n"
                "DisabledContent=0.38\nDisabledContainer=0.12\nPointerHover=true\n"
                "[Contrast]\nText=5.5\n[Motion]\nEnabled=true\n[Focus]\nVisible=keyboard\n") +
            QStringLiteral("[Control.outline]\n") + slotKeys + QStringLiteral("[Control.flat]\n") +
            slotKeys + QStringLiteral("[Control.solid]\n") + slotKeys;
        const Ini ini = Ini::parse(text);
        QCOMPARE(Rules::unknownKeys(ini), QStringList());
        QStringList problems;
        const Rules r = Rules::fromIni(ini, &problems);
        QCOMPARE(problems, QStringList());
        QCOMPARE(r.state.disabledContainer, 0.12);
        QCOMPARE(r.contrast.text, 5.5);
        QVERIFY(!r.focus.always);
    }
    void unknownKeysAreListed()
    {
        const QStringList u = Rules::unknownKeys(
            Ini::parse("[Shape]\nRadius=0\nRadus=2\n[Palette]\nText=#fff\n[Nope]\nx=1\n"));
        QCOMPARE(u,
                 (QStringList{"[Shape] Radus is unknown",
                              "[Palette] Text is unknown",
                              "[Nope] section is unknown"}));
        QVERIFY(
            Rules::unknownKeys(Ini::parse("[Control]\nprimary=#fff\n[Export]\nQT_PLUGIN_PATH=/x\n"))
                .isEmpty());
    }
    void shellPaletteMapsToQtRoles()
    {
        const Rules r = Rules::fromIni(
            Ini::parse("[Palette]\nbackground=#010203\nsurface=#040506\nelevated=#070809\n"
                       "text=#a0a1a2\naccent=#112233\noutline=#445566\ntextMuted=#778899\n"));
        QCOMPARE(r.colors.window, QColor("#010203"));
        QCOMPARE(r.colors.base, QColor("#040506"));
        QCOMPARE(r.colors.button, QColor("#070809"));
        QCOMPARE(r.colors.text, QColor("#a0a1a2"));
        QCOMPARE(r.colors.highlight, QColor("#112233"));
        QCOMPARE(r.colors.overrides.value("border"), QColor("#445566"));
        QCOMPARE(r.colors.overrides.value("placeholdertext"), QColor("#778899"));
        // [Colors] beats [Palette], key by key.
        const Rules o = Rules::fromIni(Ini::parse(
            "[Palette]\nbackground=#010203\n[Colors]\nWindow=#0a0b0c\nBorder=#ffffff\n"));
        QCOMPARE(o.colors.window, QColor("#0a0b0c"));
        QCOMPARE(o.colors.overrides.value("border"), QColor("#ffffff"));
    }
    void keysOverrideDefaults()
    {
        QStringList problems;
        const Rules r =
            Rules::fromIni(Ini::parse("[Colors]\nWindow=#010203\nBorder=#ffeedd\n"
                                      "[Shape]\nRadius=2.5\nBorderWidth=3\n"
                                      "[Style]\nColorScheme=light\n"
                                      "[Fonts]\nGeneral=Sans,11\n[Icons]\nTheme=Papirus\n"),
                           &problems);
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
        QCOMPARE(r.colors.window, QColor(1, 2, 3));
        QCOMPARE(r.colors.overrides.value("border"), QColor(0xff, 0xee, 0xdd));
        QCOMPARE(r.shape.radius, 2.5);
        QCOMPARE(r.shape.borderWidth, 3);
        QVERIFY(!r.style.dark);
        QCOMPARE(r.fonts.general, QStringLiteral("Sans,11"));
        QCOMPARE(r.icons.theme, QStringLiteral("Papirus"));
    }
    void invalidValuesKeepDefaults()
    {
        QStringList problems;
        const Rules d = Rules::defaults();
        const Rules r =
            Rules::fromIni(Ini::parse("[Colors]\nWindow=red\n[Shape]\nRadius=-1\nBorderWidth=99\n"
                                      "Spacing=x\n[Style]\nColorScheme=blue\n"),
                           &problems);
        QCOMPARE(problems.size(), 5);
        QCOMPARE(r.colors.window, d.colors.window);
        QCOMPARE(r.shape.radius, d.shape.radius);
        QCOMPARE(r.shape.borderWidth, d.shape.borderWidth);
        QCOMPARE(r.shape.spacing, d.shape.spacing);
        QCOMPARE(r.style.dark, d.style.dark);
    }
    // The shell's state amounts arrive in [State]; a bad value keeps the default.
    void stateAmountsAreRead()
    {
        const Rules d = Rules::defaults();
        QCOMPARE(d.state.hoverLayer, 0.08);
        QCOMPARE(d.state.pressedLayer, 0.14);
        QVERIFY(d.state.pointerHover);
        QStringList problems;
        const Ini ini = Ini::parse(
            "[State]\nHoverLayer=0.2\nFocusLayer=0.3\nPressedLayer=0.4\nPointerHover=false\n");
        const Rules r = Rules::fromIni(ini, &problems);
        QCOMPARE(r.state.hoverLayer, 0.2);
        QCOMPARE(r.state.focusLayer, 0.3);
        QCOMPARE(r.state.pressedLayer, 0.4);
        QVERIFY(!r.state.pointerHover);
        QVERIFY(problems.isEmpty());
        QVERIFY(Rules::unknownKeys(ini).isEmpty());
        QStringList bad;
        const Rules k =
            Rules::fromIni(Ini::parse("[State]\nHoverLayer=9\nPointerHover=maybe\n"), &bad);
        QCOMPARE(k.state.hoverLayer, 0.08);
        QVERIFY(k.state.pointerHover);
        QCOMPARE(bad.size(), 2);
    }
    // [Control.<emphasis>] names a role per state; an unknown role name is reported and the
    // slot stays unset, an unknown key or section is a typo.
    void controlSlotsAreRead()
    {
        QStringList problems;
        const Ini ini =
            Ini::parse("[Control.outline]\nrestBorder=outline\nhoverBorder=hover\n"
                       "pressedFill=containerPressed\nselectFill=container\n"
                       "selectText=containerText\ndisabledFill=disabledSurface\n"
                       "disabledBorder=disabledBorder\n"
                       "[Control.flat]\nselectFill=currentContainer\n"
                       "[Control.solid]\nrestBorder=none\npressedBorder=primaryPressed\n");
        const Rules r = Rules::fromIni(ini, &problems);
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
        QVERIFY(Rules::unknownKeys(ini).isEmpty());
        using R = Rules::Role;
        QVERIFY(r.paint.role[0][Rules::RestBorder] == R::Outline);
        QVERIFY(r.paint.role[0][Rules::HoverBorder] == R::Hover);
        QVERIFY(r.paint.role[0][Rules::PressedFill] == R::ContainerPressed);
        QVERIFY(r.paint.role[0][Rules::SelectText] == R::ContainerText);
        QVERIFY(r.paint.role[0][Rules::DisabledBorder] == R::DisabledBorder);
        QVERIFY(r.paint.role[0][Rules::PressedBorder] == R::Unset); // not named: the engine's own
        QVERIFY(r.paint.role[1][Rules::SelectFill] == R::CurrentContainer);
        QVERIFY(r.paint.role[2][Rules::RestBorder] == R::None);
        QVERIFY(r.paint.role[2][Rules::PressedBorder] == R::PrimaryPressed);
        // Every role name round-trips through its written form.
        for (int i = int(R::None); i < int(R::Count); ++i) {
            const QString text = QStringLiteral("[Control.flat]\nrestBorder=%1\n")
                                     .arg(QString::fromLatin1(Rules::roleName(R(i))));
            QStringList p;
            QVERIFY(Rules::fromIni(Ini::parse(text), &p).paint.role[1][Rules::RestBorder] == R(i));
            QVERIFY(p.isEmpty());
        }
        QStringList bad;
        const Ini wrong = Ini::parse("[Control.outline]\nrestBorder=primry\nhoverBordr=hover\n"
                                     "[Control.ghost]\nrestBorder=text\n");
        const Rules w = Rules::fromIni(wrong, &bad);
        QVERIFY(w.paint.role[0][Rules::RestBorder] == R::Unset);
        QCOMPARE(bad.size(), 1);
        QVERIFY(bad.first().contains("restBorder"));
        QCOMPARE(Rules::unknownKeys(wrong).size(), 2);
    }
    // [Emphasis] and [Element.<id>] are read; ids are checked against the element manifests.
    void emphasisAndElementsAreRead()
    {
        QStringList problems;
        const Ini ini = Ini::parse("[Emphasis]\nButton=solid\nInput=outline\nTab=flat\n"
                                   "[Element.frame]\nFill=@primary\nBorder=#102030\nText=none\n"
                                   "Radius=7\nBorderWidth=2\nPaddingX=5\nPaddingY=6\n"
                                   "MinHeight=30\nEmphasis=flat\n"
                                   "[Element.abstract-button]\nFill=#11223344\n");
        const Rules r = Rules::fromIni(ini, &problems);
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
        QVERIFY(Rules::unknownKeys(ini).isEmpty());
        QVERIFY(r.emphasis.button == Rules::Emphasis::Solid);
        QVERIFY(r.emphasis.input == Rules::Emphasis::Outline);
        QVERIFY(r.emphasis.tab == Rules::Emphasis::Flat);
        QVERIFY(r.emphasis.row == Rules::Emphasis::Default);
        QCOMPARE(r.elements.size(), 2);
        const Rules::Element *e = r.element(QStringLiteral("frame"));
        QVERIFY(e);
        QCOMPARE(e->fill, QStringLiteral("@primary"));
        QCOMPARE(e->border, QStringLiteral("#102030"));
        QCOMPARE(e->text, QStringLiteral("transparent"));
        QCOMPARE(e->radius, 7);
        QCOMPARE(e->borderWidth, 2);
        QCOMPARE(e->padX, 5);
        QCOMPARE(e->padY, 6);
        QCOMPARE(e->minHeight, 30);
        QVERIFY(e->emphasis == Rules::Emphasis::Flat);
        // A quick-only id is a manifest id too, and an unset number stays -1.
        const Rules::Element *q = r.element(QStringLiteral("abstract-button"));
        QVERIFY(q);
        QCOMPARE(q->fill, QStringLiteral("#11223344"));
        QCOMPARE(q->radius, -1);
        QVERIFY(!r.element(QStringLiteral("label")));
    }
    void badElementsAreReported()
    {
        QStringList problems;
        const Ini ini = Ini::parse("[Element.no-such-element]\nRadius=3\n"
                                   "[Element.frame]\nFill=@nonsense\nRadius=99\nBorderWidth=-1\n"
                                   "Emphasis=loud\nColour=red\n"
                                   "[Emphasis]\nButton=loud\n");
        const Rules r = Rules::fromIni(ini, &problems);
        // unknown id, bad paint, two out-of-range numbers, bad element emphasis, bad family
        QCOMPARE(problems.size(), 6);
        QVERIFY(problems.join('\n').contains(QStringLiteral("not an element id")));
        const Rules::Element *e = r.element(QStringLiteral("frame"));
        QVERIFY(e);
        QVERIFY(e->fill.isEmpty());
        QCOMPARE(e->radius, -1);
        QCOMPARE(e->borderWidth, -1);
        QVERIFY(e->emphasis == Rules::Emphasis::Default);
        QVERIFY(r.emphasis.button == Rules::Emphasis::Default);
        QVERIFY(!r.element(QStringLiteral("no-such-element")));
        // A mistyped key under a known id is listed; an unknown id is not a section the
        // key list can judge (the value reader reports it above).
        const QStringList u = Rules::unknownKeys(ini);
        QCOMPARE(u.size(), 1);
        QVERIFY(u.first().contains(QStringLiteral("Colour")));
    }
    void stateKnobsAreRead()
    {
        QStringList problems;
        const Ini ini = Ini::parse("[State]\nDisabledContent=0.5\nDisabledContainer=0.2\n"
                                   "[Contrast]\nText=7\nBoundary=4.5\nEnforce=false\n"
                                   "[Focus]\nMode=outer\nVisible=always\n"
                                   "[Selection]\nMode=solid\nBoundary=false\n"
                                   "[Motion]\nEnabled=false\nDuration=300\n");
        const Rules r = Rules::fromIni(ini, &problems);
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
        QVERIFY(Rules::unknownKeys(ini).isEmpty());
        QCOMPARE(r.state.disabledContent, 0.5);
        QCOMPARE(r.state.disabledContainer, 0.2);
        QCOMPARE(r.contrast.text, 7.0);
        QCOMPARE(r.contrast.boundary, 4.5);
        QVERIFY(!r.contrast.enforce);
        QVERIFY(r.focus.mode == Rules::Focus::Mode::Outer);
        QVERIFY(r.focus.always);
        QVERIFY(r.selection.solid);
        QVERIFY(!r.selection.boundary);
        QVERIFY(!r.motion.enabled);
        QCOMPARE(r.motion.duration, 300);
    }
    void stateKnobDefaultsAreTheShellsOwn()
    {
        const Rules r = Rules::defaults();
        QCOMPARE(r.state.disabledContent, 0.38);
        QCOMPARE(r.state.disabledContainer, 0.12);
        QCOMPARE(r.contrast.text, 4.5);
        QCOMPARE(r.contrast.boundary, 3.0);
        QVERIFY(r.contrast.enforce);
        QVERIFY(r.focus.mode == Rules::Focus::Mode::Inset);
        QVERIFY(!r.focus.always);
        QVERIFY(!r.selection.solid);
        QVERIFY(r.selection.boundary);
        QVERIFY(r.motion.enabled);
        QCOMPARE(r.motion.duration, 80);
    }
    void badStateKnobsAreReportedAndKeepTheDefault()
    {
        QStringList problems;
        const Ini ini = Ini::parse("[State]\nDisabledContent=2\nDisabledContainer=-1\n"
                                   "[Contrast]\nText=0.5\nBoundary=30\nEnforce=maybe\n"
                                   "[Focus]\nMode=glow\nVisible=never\n"
                                   "[Selection]\nMode=loud\nBoundary=perhaps\n"
                                   "[Motion]\nEnabled=sometimes\nDuration=5000\n"
                                   "[Motion]\nDuraton=5\n");
        const Rules r = Rules::fromIni(ini, &problems);
        QCOMPARE(problems.size(), 11); // one per bad value; the typo is an unknown key
        const Rules d = Rules::defaults();
        QCOMPARE(r.state.disabledContent, d.state.disabledContent);
        QCOMPARE(r.state.disabledContainer, d.state.disabledContainer);
        QCOMPARE(r.contrast.text, d.contrast.text);
        QCOMPARE(r.contrast.boundary, d.contrast.boundary);
        QVERIFY(r.contrast.enforce);
        QVERIFY(r.focus.mode == Rules::Focus::Mode::Inset);
        QVERIFY(!r.selection.solid);
        QCOMPARE(r.motion.duration, d.motion.duration);
        QVERIFY(Rules::unknownKeys(ini).join('\n').contains(QStringLiteral("Duraton")));
    }
    void sampleConfigEqualsDefaults()
    {
        const QString path = QStringLiteral(RICE_SOURCE_DIR "/data/qt6.conf");
        QVERIFY(QFileInfo::exists(path));
        QStringList problems;
        const Ini ini = Ini::load(path);
        QVERIFY(ini.issues().isEmpty());
        const Rules r = Rules::fromIni(ini, &problems);
        const Rules d = Rules::defaults();
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
        QCOMPARE(r.colors.window, d.colors.window);
        QCOMPARE(r.colors.windowText, d.colors.windowText);
        QCOMPARE(r.colors.base, d.colors.base);
        QCOMPARE(r.colors.alternateBase, d.colors.alternateBase);
        QCOMPARE(r.colors.text, d.colors.text);
        QCOMPARE(r.colors.button, d.colors.button);
        QCOMPARE(r.colors.buttonText, d.colors.buttonText);
        QCOMPARE(r.colors.highlight, d.colors.highlight);
        QCOMPARE(r.colors.highlightedText, d.colors.highlightedText);
        QCOMPARE(r.colors.link, d.colors.link);
        QCOMPARE(r.colors.toolTipBase, d.colors.toolTipBase);
        QCOMPARE(r.colors.toolTipText, d.colors.toolTipText);
        QCOMPARE(r.colors.accent, d.colors.accent);
        QCOMPARE(r.shape.radius, d.shape.radius);
        QCOMPARE(r.shape.borderWidth, d.shape.borderWidth);
        QCOMPARE(r.shape.focusWidth, d.shape.focusWidth);
        QCOMPARE(r.shape.focusOffset, d.shape.focusOffset);
        QCOMPARE(r.shape.spacing, d.shape.spacing);
        QCOMPARE(r.shape.padding, d.shape.padding);
        QCOMPARE(r.shape.controlHeight, d.shape.controlHeight);
        QCOMPARE(r.shape.scrollBarWidth, d.shape.scrollBarWidth);
        QCOMPARE(r.shape.indicatorSize, d.shape.indicatorSize);
        QCOMPARE(r.style.dark, d.style.dark);
    }
    static void write(const QString &path, const char *text)
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }
    void paletteIsBaseAndConfigOverrides()
    {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        write(d.filePath("qt6-palette.ini"), "[Colors]\nWindow=#010203\nBase=#040506\n");
        write(d.filePath("qt6.conf"), "[Colors]\nBase=#0a0b0c\n[Shape]\nRadius=3\n");
        const Rules r = Rules::loadFrom(d.filePath("qt6.conf"));
        QCOMPARE(r.colors.window, QColor(1, 2, 3));  // from the palette
        QCOMPARE(r.colors.base, QColor(10, 11, 12)); // config wins
        QCOMPARE(r.shape.radius, 3.0);
    }
    void sourcePathRelativeAndAbsolute()
    {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        write(d.filePath("other.ini"), "[Colors]\nWindow=#111111\n");
        write(d.filePath("qt6.conf"), "[Source]\nPath=other.ini\n");
        QCOMPARE(Rules::loadFrom(d.filePath("qt6.conf")).colors.window, QColor(0x11, 0x11, 0x11));
        write(d.filePath("abs.conf"),
              qPrintable("[Source]\nPath=" + d.filePath("other.ini") + "\n"));
        QCOMPARE(Rules::loadFrom(d.filePath("abs.conf")).colors.window, QColor(0x11, 0x11, 0x11));
    }
    void emptyValueResetsToDefault()
    {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        write(d.filePath("qt6-palette.ini"), "[Colors]\nWindow=#010203\nBase=#040506\n");
        write(d.filePath("qt6.conf"), "[Colors]\nWindow=\n[Shape]\nRadius=\n[Fonts]\nGeneral=\n");
        QStringList problems;
        const Rules r = Rules::fromIni(Ini::merged(Ini::load(d.filePath("qt6-palette.ini")),
                                                   Ini::load(d.filePath("qt6.conf"))),
                                       &problems);
        QVERIFY2(problems.isEmpty(), qPrintable(problems.join('\n')));
        QCOMPARE(r.colors.window, Rules::defaults().colors.window); // reset
        QCOMPARE(r.colors.base, QColor(4, 5, 6));                   // kept
        QCOMPARE(r.shape.radius, Rules::defaults().shape.radius);
        QCOMPARE(r.fonts.general, Rules::defaults().fonts.general);
    }
    void fontsParseBothWays()
    {
        QFont f;
        QVERIFY(Rules::parseFont("Inter 10", &f));
        QCOMPARE(f.family(), QStringLiteral("Inter"));
        QCOMPARE(f.pointSizeF(), 10.0);
        QVERIFY(Rules::parseFont("Noto Sans 10.5", &f));
        QCOMPARE(f.family(), QStringLiteral("Noto Sans"));
        QCOMPARE(f.pointSizeF(), 10.5);
        QVERIFY(Rules::parseFont("Inter Bold Italic 9", &f));
        QCOMPARE(f.family(), QStringLiteral("Inter"));
        QVERIFY(f.bold() && f.italic());
        QCOMPARE(f.pointSizeF(), 9.0);
        QVERIFY(Rules::parseFont("Noto Sans,11", &f));
        QCOMPARE(f.family(), QStringLiteral("Noto Sans"));
        QCOMPARE(f.pointSizeF(), 11.0);
        QVERIFY(Rules::parseFont("Monospace", &f)); // no size: Qt's default size stays
        QCOMPARE(f.family(), QStringLiteral("Monospace"));
        QVERIFY(!Rules::parseFont("", &f));
        QVERIFY(!Rules::parseFont("  ", &f));
        QVERIFY(!Rules::parseFont("0", &f));
        QVERIFY(!Rules::parseFont("Inter 0", &f));
    }
    void missingOrInvalidPaletteFallsBack()
    {
        QTemporaryDir d;
        QVERIFY(d.isValid());
        write(d.filePath("qt6.conf"), "[Shape]\nRadius=4\n");
        Rules r = Rules::loadFrom(d.filePath("qt6.conf"));
        QCOMPARE(r.colors.window, Rules::defaults().colors.window);
        QCOMPARE(r.shape.radius, 4.0);
        write(d.filePath("qt6-palette.ini"), "garbage\n[Colors]\nWindow=nope\n");
        r = Rules::loadFrom(d.filePath("qt6.conf"));
        QCOMPARE(r.colors.window, Rules::defaults().colors.window);
    }
    void selectionKeys()
    {
        const Rules plain =
            Rules::fromIni(Ini::parse("[Palette]\nbackground=#ffffff\naccent=#ffffff\n"));
        QVERIFY(plain.colors.highlightedText != plain.colors.highlight);
        const Rules r = Rules::fromIni(Ini::parse(
            "[Palette]\nselection=#336699\n[Control]\nselectionText=#ffeeaa\ntrack=#101010\n"));
        QCOMPARE(r.colors.highlight, QColor("#336699"));
        QCOMPARE(r.colors.highlightedText, QColor("#ffeeaa"));
        QCOMPARE(r.colors.control.value("track"), QColor("#101010"));
        QVERIFY(r.colors.explicitSelection);
    }
    void configPath()
    {
        qputenv("RICE_QT6_CONFIG", "/tmp/x.conf");
        QCOMPARE(Rules::configPath(), QStringLiteral("/tmp/x.conf"));
        qunsetenv("RICE_QT6_CONFIG");
        QVERIFY(Rules::configPath().endsWith("/rice/qt6.conf"));
    }
};

QTEST_APPLESS_MAIN(TestRules)
#include "test-rules.moc"
