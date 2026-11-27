// SPDX-License-Identifier: GPL-3.0-or-later
// Renders the Rice Quick Controls style offscreen (software scene graph) and checks the pixels the
// rules decide, the way test-render does for widgets. ctest runs it twice: with the defaults
// (RICE_QUICK_CASE=default) and with tests/data/quick.conf (RICE_QUICK_CASE=configured).
#include <QtQml>
#include <QtQuick>
#include <QtTest>
#include <memory>

#include "theme.h"

using namespace rice;

// Every QML warning of the run (a binding error, a missing property, a type error).
static QStringList g_warnings;
static void collect(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    if (type == QtWarningMsg || type == QtCriticalMsg)
        g_warnings << msg;
    else if (type == QtFatalMsg)
        fprintf(stderr, "FATAL: %s\n", qPrintable(msg));
}

class TestQuick : public QObject
{
    Q_OBJECT
    QQmlEngine *m_engine = nullptr;
    std::unique_ptr<Theme> m_theme;

    // A state change fades over [Motion] Duration (80 ms by default): look once it has settled.
    static constexpr int kFade = 250;

    // One control on a window of its own, painted at rest unless `hover` moves the pointer in.
    QImage shot(const QByteArray &body,
                bool hover = false,
                bool press = false,
                const QSize &size = QSize(160, 60))
    {
        QQmlComponent comp(m_engine);
        comp.setData("import QtQuick\nimport QtQuick.Controls\n" + body, QUrl("inline.qml"));
        std::unique_ptr<QObject> root(comp.create());
        if (!root)
            qFatal("%s", qPrintable(comp.errorString()));
        QQuickWindow win;
        win.resize(size);
        win.setColor(m_theme->palette().color(QPalette::Window));
        auto *item = qobject_cast<QQuickItem *>(root.get());
        item->setParentItem(win.contentItem());
        item->setPosition(QPointF(10, 10));
        win.show();
        if (!QTest::qWaitForWindowExposed(&win))
            qFatal("window not exposed");
        if (hover || press) {
            QTest::mouseMove(
                &win, QPoint(150, 55)); // a move to where the last window's pointer was is dropped
            QTest::qWait(20);
            QTest::mouseMove(&win, QPoint(30, 25));
            QTest::qWait(kFade);
        }
        if (press) {
            QTest::mousePress(&win, Qt::LeftButton, {}, QPoint(30, 25));
            QTest::qWait(kFade);
        }
        QImage img = win.grabWindow().convertToFormat(QImage::Format_ARGB32);
        if (press)
            QTest::mouseRelease(&win, Qt::LeftButton, {}, QPoint(30, 25));
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            img.save(QString::fromLocal8Bit(dir) + "/quick-" +
                     QString::number(qHash(body) % 100000) + ".png");
        return img;
    }
    // The pixel inside the control, away from its label.
    static QRgb inside(const QImage &img)
    {
        return img.pixelColor(14, 25).rgb();
    }
    static int count(const QImage &img, const QColor &c, int tol = 0)
    {
        int n = 0;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x) {
                const QColor p = img.pixelColor(x, y);
                n += qAbs(p.red() - c.red()) <= tol && qAbs(p.green() - c.green()) <= tol &&
                     qAbs(p.blue() - c.blue()) <= tol;
            }
        return n;
    }
    bool configured() const
    {
        return qgetenv("RICE_QUICK_CASE") == "configured";
    }

  private slots:
    void initTestCase()
    {
        m_engine = new QQmlEngine(this);
        m_engine->addImportPath(QString::fromLocal8Bit(qgetenv("RICE_QUICK_QML")));
        m_theme = std::make_unique<Theme>(Rules::load());
    }

    // Every control of the style instantiates, enabled and disabled, without a QML warning.
    void everyControlLoads_data()
    {
        QTest::addColumn<QByteArray>("type");
        for (const char *t : {"Button",        "ToolButton",    "TabButton",
                              "CheckBox",      "RadioButton",   "Switch",
                              "CheckDelegate", "RadioDelegate", "SwitchDelegate",
                              "SwipeDelegate", "ItemDelegate",  "TextField",
                              "TextArea",      "SpinBox",       "ComboBox { model: [\"a\"] }",
                              "Slider",        "RangeSlider",   "Dial",
                              "ScrollBar",     "DelayButton",   "MenuItem",
                              "MenuBarItem"})
            QTest::newRow(t) << QByteArray(t);
    }
    void everyControlLoads()
    {
        QFETCH(QByteArray, type);
        for (const char *on : {"true", "false"}) {
            g_warnings.clear();
            QByteArray src = type.contains('{') ? type : type + " { }";
            src.chop(1); // the closing brace
            src += QByteArray("\nenabled: ") + on + "\n}";
            (void)shot(src, true);
            QVERIFY2(g_warnings.isEmpty(), qPrintable(g_warnings.join('\n')));
        }
    }

    // A drawer slides in on open(): the style gives it the transitions that move its position from
    // 0 to 1. Without them it reported itself open and stayed off-screen until it was dragged.
    void drawerSlidesInWhenOpened()
    {
        QQmlComponent comp(m_engine);
        comp.setData("import QtQuick\nimport QtQuick.Controls\n"
                     "Item { property alias d: drawer\n"
                     "  Drawer { id: drawer; width: 100; height: 100 } }",
                     QUrl("inline.qml"));
        std::unique_ptr<QObject> root(comp.create());
        if (!root)
            qFatal("%s", qPrintable(comp.errorString()));
        QQuickWindow win;
        win.resize(200, 120);
        auto *item = qobject_cast<QQuickItem *>(root.get());
        item->setParentItem(win.contentItem());
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));
        QObject *drawer = root->property("d").value<QObject *>();
        QCOMPARE(drawer->property("position").toReal(), 0.0);
        QMetaObject::invokeMethod(drawer, "open");
        QTRY_COMPARE_WITH_TIMEOUT(drawer->property("position").toReal(), 1.0, 2000);
        QMetaObject::invokeMethod(drawer, "close");
        QTRY_COMPARE_WITH_TIMEOUT(drawer->property("position").toReal(), 0.0, 2000);
    }

    // The label of a list row sits at the start of the row, as in every style; centred, a drawer's
    // menu looked like a column of buttons.
    void itemDelegateLabelStartsTheRow()
    {
        const QImage img =
            shot("ItemDelegate { text: \"Item\"; width: 140 }", false, false, QSize(160, 60));
        const QColor ink = m_theme->palette().color(QPalette::Active, QPalette::Text);
        QVERIFY(count(img.copy(0, 0, 70, 60), ink, 40) > 10);
        QCOMPARE(count(img.copy(80, 0, 80, 60), ink, 40), 0);
    }

    // The calendar controls take their ink from the theme, not from the palette the application
    // hands them (here a red one, which the Basic style would paint with).
    void calendarControlsAreInkedByTheTheme_data()
    {
        QTest::addColumn<QByteArray>("body");
        QTest::addColumn<int>("role");
        const QByteArray red = "palette.text: \"#ff0000\"; palette.windowText: \"#ff0000\"\n";
        QTest::newRow("month grid")
            << ("MonthGrid { month: 10; year: 2026; locale: Qt.locale(\"en_US\")\n" + red + "}")
            << int(QPalette::Text);
        QTest::newRow("day of week row")
            << ("DayOfWeekRow { locale: Qt.locale(\"en_US\")\n" + red + "}")
            << int(QPalette::WindowText);
        QTest::newRow("week number column")
            << ("WeekNumberColumn { month: 10; year: 2026; locale: Qt.locale(\"en_US\")\n" + red +
                "}")
            << int(QPalette::WindowText);
    }
    void calendarControlsAreInkedByTheTheme()
    {
        QFETCH(QByteArray, body);
        QFETCH(int, role);
        g_warnings.clear();
        const QImage img = shot(body, false, false, QSize(320, 220));
        QVERIFY2(g_warnings.isEmpty(), qPrintable(g_warnings.join('\n')));
        const QColor ink = m_theme->palette().color(QPalette::Active, QPalette::ColorRole(role));
        QVERIFY(count(img, ink) > 20);
        QCOMPARE(count(img, QColor(255, 0, 0), 40), 0);
        QCOMPARE(count(img, QColor(Qt::black), 40), 0);
    }

    // The fade of a state change is [Motion]: its Duration, or none when Enabled is off.
    void motionDurationFollowsTheRules()
    {
        QQmlComponent comp(m_engine);
        comp.setData("import QtQuick\nimport rice\nItem { property int d: Rice.motionDuration }",
                     QUrl("inline.qml"));
        std::unique_ptr<QObject> root(comp.create());
        QVERIFY2(root, qPrintable(comp.errorString()));
        const Rules::Motion &m = m_theme->rules().motion;
        QCOMPARE(root->property("d").toInt(), m.enabled ? m.duration : 0);
    }

    void buttonRestsOnTheButtonColour()
    {
        if (configured())
            QSKIP("defaults only");
        const QImage img = shot("Button { text: \"\"; width: 120; height: 32 }");
        QCOMPARE(inside(img), m_theme->palette().color(QPalette::Button).rgb());
    }
    // The disabled slot decides the fill; the 0.6 opacity of the old style is gone.
    void disabledButtonUsesTheDisabledFill()
    {
        if (configured())
            QSKIP("defaults only");
        const QImage img = shot("Button { text: \"\"; enabled: false; width: 120; height: 32 }");
        QCOMPARE(inside(img), m_theme->disabledFill().rgb());
    }
    void checkedButtonIsTheTonalContainer()
    {
        if (configured())
            QSKIP("defaults only");
        const QImage img =
            shot("Button { text: \"\"; checkable: true; checked: true; width: 120; height: 32 }");
        QCOMPARE(inside(img), m_theme->container().rgb());
    }
    void hoverMovesTheButtonFill()
    {
        if (configured())
            QSKIP("defaults only");
        const QByteArray b = "Button { text: \"\"; hoverEnabled: true; width: 120; height: 32 }";
        QVERIFY(inside(shot(b, true)) != inside(shot(b)));
    }

    void checkedIndicatorsArePrimaryAndDisabledOnesAreMuted()
    {
        if (configured())
            QSKIP("defaults only");
        const QColor on = m_theme->primary();
        for (const char *t : {"CheckBox", "RadioButton", "Switch"}) {
            const QByteArray open = QByteArray(t) + " { text: \"\"; checked: true";
            QVERIFY2(count(shot(open + " }"), on, 6) > 20, t);
            const QColor dim = m_theme->disabledStrong(m_theme->primary());
            QVERIFY2(count(shot(open + "; enabled: false }"), dim, 6) > 20, t);
            QCOMPARE(count(shot(open + "; enabled: false }"), on, 0), 0);
            // Unchecked has the family's boundary; checked has none of its own.
            QVERIFY2(count(shot(QByteArray(t) + " { text: \"\" }"), m_theme->border(), 12) > 4, t);
            QCOMPARE(count(shot(open + " }"), m_theme->border(), 0), 0);
            // Unchecked rests on the base colour.
            QVERIFY2(count(shot(QByteArray(t) + " { text: \"\" }"),
                           m_theme->palette().color(QPalette::Base)) > 20,
                     t);
        }
    }
    void textFieldIsTheBaseAndDisabledIsTheDisabledFill()
    {
        if (configured())
            QSKIP("defaults only");
        const QImage on = shot("TextField { width: 120 }");
        QCOMPARE(on.pixelColor(30, 25).rgb(), m_theme->palette().color(QPalette::Base).rgb());
        const QImage off = shot("TextField { width: 120; enabled: false }");
        QCOMPARE(off.pixelColor(30, 25).rgb(), m_theme->disabledFill().rgb());
    }
    void disabledHandleIsTheDisabledFill()
    {
        if (configured())
            QSKIP("defaults only");
        QVERIFY(count(shot("Slider { value: 0.5; width: 120; enabled: false }"),
                      m_theme->disabledFill(),
                      0) > 20);
        QVERIFY(count(shot("Slider { value: 0.5; width: 120 }"), m_theme->primary(), 0) > 20);
    }
    // The profile's select slots decide the current row and the current menu item.
    void currentRowFollowsTheSelectSlot()
    {
        const QColor row = configured() ? m_theme->primary() : m_theme->container();
        QCOMPARE(
            inside(shot("ItemDelegate { text: \"\"; highlighted: true; width: 120; height: 32 }")),
            row.rgb());
        const QColor menu = configured()
                                ? m_theme->primary()
                                : m_theme->hover(m_theme->paintColor(QStringLiteral("@elevated")));
        QCOMPARE(inside(shot("MenuItem { text: \"\"; highlighted: true; width: 120; height: 32 }")),
                 menu.rgb());
    }

    // The item under the pointer in an open menu is lit, and the wash is taken from the menu's
    // own surface, as the widget menu does; from the window colour it all but vanished.
    void menuItemUnderThePointerIsLit()
    {
        QQmlComponent comp(m_engine);
        comp.setData("import QtQuick\nimport QtQuick.Controls\n"
                     "Menu { popupType: Popup.Item; width: 140\n"
                     "  MenuItem { text: \"Alpha\" }\n  MenuItem { text: \"Beta\" }\n"
                     "  MenuItem { text: \"Gamma\" } }",
                     QUrl("inline.qml"));
        std::unique_ptr<QObject> root(comp.create());
        if (!root)
            qFatal("%s", qPrintable(comp.errorString()));
        QQuickWindow win;
        win.resize(200, 160);
        win.setColor(m_theme->palette().color(QPalette::Window));
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));
        QMetaObject::invokeMethod(root.get(), "popup", Q_ARG(QQuickItem *, win.contentItem()));
        QTest::qWait(kFade);
        QTest::mouseMove(&win, QPoint(190, 150));
        QTest::qWait(kFade);
        const QColor surface = m_theme->paintColor(QStringLiteral("@elevated"));
        QCOMPARE(win.grabWindow().pixelColor(120, 50).rgb(), surface.rgb());
        QTest::mouseMove(&win, QPoint(60, 50));
        QTest::qWait(kFade);
        const QColor lit = win.grabWindow().pixelColor(120, 50);
        QCOMPARE(lit.rgb(), (m_theme->hover(configured() ? m_theme->primary() : surface)).rgb());
        QVERIFY(lit.rgb() != surface.rgb());
        QCOMPARE(win.grabWindow().pixelColor(120, 80).rgb(), surface.rgb()); // the next item
    }

    // Moving from one menu item to the next fades the old wash out and the new one in. Every
    // frame of both fades stays between the two shades: a fade that went through transparent
    // black dipped below the menu's own colour, which showed as a flicker.
    void menuItemFadeStaysBetweenItsShades()
    {
        QQmlComponent comp(m_engine);
        comp.setData("import QtQuick\nimport QtQuick.Controls\n"
                     "Menu { popupType: Popup.Item; width: 140\n"
                     "  MenuItem { text: \"Alpha\" }\n  MenuItem { text: \"Beta\" }\n"
                     "  MenuItem { text: \"Gamma\" } }",
                     QUrl("inline.qml"));
        std::unique_ptr<QObject> root(comp.create());
        if (!root)
            qFatal("%s", qPrintable(comp.errorString()));
        QQuickWindow win;
        win.resize(200, 160);
        win.setColor(m_theme->palette().color(QPalette::Window));
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));
        QMetaObject::invokeMethod(root.get(), "popup", Q_ARG(QQuickItem *, win.contentItem()));
        QTest::qWait(kFade);
        QTest::mouseMove(&win, QPoint(190, 150));
        QTest::qWait(kFade);
        const QPoint beta(120, 50);
        const QPoint gamma(120, 80);
        const QColor gammaRest = win.grabWindow().pixelColor(gamma);
        QTest::mouseMove(&win, QPoint(60, beta.y()));
        QTest::qWait(kFade);
        const QColor betaLit = win.grabWindow().pixelColor(beta);
        QTest::mouseMove(&win, QPoint(60, gamma.y()));
        QVector<QImage> frames;
        for (int i = 0; i < 14; ++i) {
            QTest::qWait(20);
            frames.append(win.grabWindow());
        }
        const QColor betaRest = frames.last().pixelColor(beta);
        const QColor gammaLit = frames.last().pixelColor(gamma);
        QVERIFY(betaLit.rgb() != betaRest.rgb());
        QVERIFY(gammaLit.rgb() != gammaRest.rgb());
        const auto within = [](const QColor &c, const QColor &a, const QColor &b) {
            const auto in = [](int v, int x, int y) { return v >= qMin(x, y) && v <= qMax(x, y); };
            return in(c.red(), a.red(), b.red()) && in(c.green(), a.green(), b.green()) &&
                   in(c.blue(), a.blue(), b.blue());
        };
        for (const QImage &f : frames) {
            QVERIFY2(within(f.pixelColor(beta), betaLit, betaRest),
                     qPrintable(f.pixelColor(beta).name()));
            QVERIFY2(within(f.pixelColor(gamma), gammaRest, gammaLit),
                     qPrintable(f.pixelColor(gamma).name()));
        }
    }

    // A menu bar entry follows the widget menu bar: flat at rest, the hover wash once the pointer
    // reaches it, the selected look while its menu is open.
    void menuBarEntryHoverIsAWash()
    {
        QQmlComponent comp(m_engine);
        comp.setData("import QtQuick\nimport QtQuick.Controls\n"
                     "MenuBar { Menu { title: \"File\"; MenuItem { text: \"A\" } }\n"
                     "  Menu { title: \"Edit\"; MenuItem { text: \"B\" } } }",
                     QUrl("inline.qml"));
        std::unique_ptr<QObject> root(comp.create());
        if (!root)
            qFatal("%s", qPrintable(comp.errorString()));
        QQuickWindow win;
        win.resize(240, 80);
        const QColor window = m_theme->palette().color(QPalette::Window);
        win.setColor(window);
        auto *bar = qobject_cast<QQuickItem *>(root.get());
        bar->setParentItem(win.contentItem());
        win.show();
        QVERIFY(QTest::qWaitForWindowExposed(&win));
        QTest::mouseMove(&win, QPoint(230, 70));
        QTest::qWait(kFade);
        const auto entry = [&] { return win.grabWindow().pixelColor(10, 3).rgb(); };
        QCOMPARE(entry(), window.rgb());
        QTest::mouseMove(&win, QPoint(10, 15));
        QTest::qWait(kFade);
        const QRgb hover = entry();
        QCOMPARE(hover, m_theme->hover(window).rgb());
        QTest::mouseClick(&win, Qt::LeftButton, {}, QPoint(10, 15));
        QTest::qWait(kFade);
        QVERIFY(entry() != hover);
        QVERIFY(entry() != window.rgb());
    }

    // [Element.button] replaces the resting look, as [Element.push-button] does for widgets.
    // Hover still lifts a selected fill (the shell's hoverLift), also when the producer names the
    // container as the select slot.
    void hoverLiftsASelectedFill()
    {
        const QByteArray b =
            "Button { text: \"\"; checkable: true; checked: true; hoverEnabled: true; "
            "width: 120; height: 32 }";
        QVERIFY(inside(shot(b, true)) != inside(shot(b)));
    }
    // The label takes the state's text: hoverText hovered, containerText pressed or checked.
    void buttonLabelFollowsTheState()
    {
        if (!configured())
            QSKIP("needs the [Control] text roles of quick.conf");
        const QColor hot("#ff00ff"), tonal("#00ffff");
        const QByteArray b =
            "Button { text: \"WWWWWW\"; hoverEnabled: true; width: 120; height: 32 }";
        QCOMPARE(count(shot(b), hot, 40), 0);
        QVERIFY(count(shot(b, true), hot, 40) > 20);
        QVERIFY(count(shot(b, true, true), tonal, 40) > 20);
        QCOMPARE(count(shot(b, true, true), hot, 40), 0);
        QVERIFY(count(shot("Button { text: \"WWWWWW\"; checkable: true; checked: true; width: 120; "
                           "height: 32 }"),
                      tonal,
                      40) > 20);
    }
    void elementOverrideShapesTheButton()
    {
        if (!configured())
            QSKIP("configured only");
        const QImage img = shot("Button { text: \"\"; width: 120; height: 32 }");
        QCOMPARE(inside(img), QColor("#336699").rgb());
        QCOMPARE(img.pixelColor(10, 25).rgb(), QColor("#ffcc00").rgb()); // the 3 px border
        QCOMPARE(img.pixelColor(10 + 3, 25).rgb(), QColor("#336699").rgb());
        // Sharp corners: the corner pixel is painted.
        QCOMPARE(img.pixelColor(10, 10).rgb(), QColor("#ffcc00").rgb());
    }
    // A radio button's outline follows [Shape.radio] (a radius of half its box or more is a
    // circle), in Quick as in the widgets. Nothing in the QML fixes the shape.
    void radioIndicatorFollowsTheDesign()
    {
        if (qgetenv("RICE_QUICK_CASE") != "radio")
            QSKIP("radio only");
        const QImage img = shot("RadioButton { text: \"\"; checked: true }");
        const QColor bg = m_theme->palette().color(QPalette::Window);
        const auto marked = [&](int x, int y) {
            const QColor c = img.pixelColor(x, y);
            return qAbs(c.red() - bg.red()) + qAbs(c.green() - bg.green()) +
                       qAbs(c.blue() - bg.blue()) >
                   48;
        };
        int left = img.width(), top = img.height(), right = -1;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x)
                if (marked(x, y)) {
                    left = qMin(left, x);
                    top = qMin(top, y);
                    right = qMax(right, x);
                }
        QVERIFY(right > left);
        // The bounding square's corner is bare, while the rim's midpoints are inked.
        QVERIFY(!marked(left, top));
        QVERIFY(marked((left + right) / 2, top));
    }
    // With a square [Shape.radio] the radio button's dot is square too, and a switch (a family of
    // its own) keeps its pill track.
    void squareRadioHoldsASquareDotAndAPillSwitch()
    {
        if (qgetenv("RICE_QUICK_CASE") != "radiosquare")
            QSKIP("radiosquare only");
        const QImage radio = shot("RadioButton { text: \"\"; checked: true }");
        const QColor bg = m_theme->palette().color(QPalette::Window);
        const auto marked = [&](const QImage &img, int x, int y) {
            const QColor c = img.pixelColor(x, y);
            return qAbs(c.red() - bg.red()) + qAbs(c.green() - bg.green()) +
                       qAbs(c.blue() - bg.blue()) >
                   48;
        };
        const auto corner = [&](const QImage &img, int &left, int &top, int &right) {
            left = img.width();
            top = img.height();
            right = -1;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    if (marked(img, x, y)) {
                        left = qMin(left, x);
                        top = qMin(top, y);
                        right = qMax(right, x);
                    }
        };
        int left, top, right;
        corner(radio, left, top, right);
        QVERIFY(right > left);
        // The ring is square: its bounding square's corner is inked.
        QVERIFY(marked(radio, left, top));
        // The dot: from the centre outwards while it keeps the mark's colour.
        const int cx = (left + right) / 2, cy = (top + (top + right - left)) / 2;
        const QColor ink = radio.pixelColor(cx, cy);
        const auto dotted = [&](int x, int y) {
            const QColor c = radio.pixelColor(x, y);
            return qAbs(c.red() - ink.red()) + qAbs(c.green() - ink.green()) +
                       qAbs(c.blue() - ink.blue()) <=
                   48;
        };
        int dl = cx, dt = cy;
        while (dotted(dl - 1, cy))
            --dl;
        while (dotted(cx, dt - 1))
            --dt;
        QVERIFY(dl > left + 2 && dt > top + 2);
        QVERIFY(dotted(dl, dt));
        // A switch is not a radio: its track keeps the corners of its own family (a pill here).
        const QImage sw = shot("Switch { text: \"\" }");
        corner(sw, left, top, right);
        QVERIFY(right > left);
        QVERIFY(!marked(sw, left, top));
    }
    // With a square [Shape.switch] the switch's track and its knob have square corners: a switch
    // is its own family, so the radio's radius never reaches it.
    void squareSwitchHoldsASquareKnob()
    {
        if (qgetenv("RICE_QUICK_CASE") != "switchsquare")
            QSKIP("switchsquare only");
        const QImage img = shot("Switch { text: \"\"; checked: true }");
        const QColor bg = m_theme->palette().color(QPalette::Window);
        const auto near = [](const QColor &a, const QColor &b) {
            return qAbs(a.red() - b.red()) + qAbs(a.green() - b.green()) +
                       qAbs(a.blue() - b.blue()) <=
                   48;
        };
        int left = img.width(), top = img.height(), right = -1, bottom = -1;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x)
                if (!near(img.pixelColor(x, y), bg)) {
                    left = qMin(left, x);
                    top = qMin(top, y);
                    right = qMax(right, x);
                    bottom = qMax(bottom, y);
                }
        QVERIFY(right > left && bottom > top);
        // The track: its bounding box's corner is inked.
        QVERIFY(!near(img.pixelColor(left, top), bg));
        // The knob (checked: at the right end): its centre's colour, run out to its edges.
        const int cy = (top + bottom) / 2, cx = right - (bottom - top) / 2;
        const QColor ink = img.pixelColor(cx, cy);
        int kl = cx, kt = cy;
        while (near(img.pixelColor(kl - 1, cy), ink))
            --kl;
        while (near(img.pixelColor(cx, kt - 1), ink))
            --kt;
        QVERIFY(kl > left + 1 && kt > top + 1);
        QVERIFY(near(img.pixelColor(kl, kt), ink));
    }
    // [Emphasis] Tab=flat with [Control.flat] selectFill decides the current tab's fill.
    void tabFollowsTheSelectSlot()
    {
        if (!configured())
            QSKIP("configured only");
        const QImage img = shot("TabButton { text: \"\"; checked: true; width: 120; height: 32 }");
        QCOMPARE(inside(img), m_theme->primary().rgb());
    }
    // A fill-less tool button rests transparent and is only washed when touched.
    void toolButtonRestsOnTheWindow()
    {
        const QImage img =
            shot("ToolButton { text: \"\"; hoverEnabled: true; width: 40; height: 32 }");
        QCOMPARE(img.pixelColor(14, 25).rgb(), m_theme->palette().color(QPalette::Window).rgb());
    }
};

int main(int argc, char **argv)
{
    qInstallMessageHandler(collect);
    qputenv("QT_QPA_PLATFORM", "offscreen");
    qputenv("QT_QUICK_BACKEND", "software");
    qputenv("QT_QUICK_CONTROLS_STYLE", "rice");
    QGuiApplication app(argc, argv);
    TestQuick t;
    return QTest::qExec(&t, argc, argv);
}

#include "test-quick.moc"
