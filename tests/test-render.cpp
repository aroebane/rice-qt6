// SPDX-License-Identifier: GPL-3.0-or-later
// Renders widgets offscreen with RiceStyle and checks pixels that the rules decide.
// Set RICE_RENDER_DIR to also write PNGs for a visual check.
#include <QtTest>
#include <QtWidgets>
#include <functional>
#include <memory>

#include "hooks.h"
#include "ricestyle.h"

using namespace rice;

static const QStyle::State kbFocus = QStyle::State_HasFocus | QStyle::State_KeyboardFocusChange;

class TestRender : public QObject
{
    Q_OBJECT
    RiceStyle *m_style = nullptr;
    Rules m_rules;

    QImage shot(QWidget *w, const char *name)
    {
        w->setStyle(m_style);
        w->setPalette(m_style->theme().palette());
        for (QWidget *c : w->findChildren<QWidget *>())
            c->setStyle(m_style);
        w->show();
        QImage img = w->grab().toImage().convertToFormat(QImage::Format_ARGB32);
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            img.save(QString::fromLocal8Bit(dir) + "/" + name + ".png");
        return img;
    }

  private slots:
    void initTestCase()
    {
        // RICE_RENDER_CONFIG=<file> renders a config's look instead of the defaults (a visual
        // check; the pixel assertions below describe the defaults and may then fail).
        const QByteArray cfg = qgetenv("RICE_RENDER_CONFIG");
        m_rules = cfg.isEmpty() ? Rules::defaults() : Rules::loadFrom(QString::fromLocal8Bit(cfg));
        m_style = new RiceStyle(m_rules);
    }
    void cleanupTestCase()
    {
        delete m_style;
    }

    void styleIsNamedRice()
    {
        QCOMPARE(m_style->objectName(), QStringLiteral("rice"));
    }

    void pushButtonUsesButtonColor()
    {
        QPushButton b("Hello");
        b.resize(120, 32);
        const QImage img = shot(&b, "button");
        QCOMPARE(img.pixelColor(10, 16), m_rules.colors.button);
        QVERIFY(b.sizeHint().height() >= m_rules.shape.controlHeight);
    }
    void checkedBoxUsesAccent()
    {
        QCheckBox c("x");
        c.setChecked(true);
        c.resize(80, 24);
        const QImage img = shot(&c, "checkbox");
        const int s = m_rules.shape.indicatorSize;
        // The box starts after the room the focus ring keeps; just inside its left edge, away
        // from the tick, the fill is the accent.
        const int room = m_rules.shape.focusWidth > 0 ? m_rules.shape.focusWidth + 2 : 0;
        QCOMPARE(img.pixelColor(room + 2, 24 / 2 - s / 2 + 2), m_rules.colors.accent);
    }
    void progressBarFillIsAccent()
    {
        QProgressBar p;
        p.setRange(0, 100);
        p.setValue(50);
        p.setTextVisible(false);
        p.resize(200, 12);
        const QImage img = shot(&p, "progress");
        QCOMPARE(img.pixelColor(20, 6), m_rules.colors.accent);
        QVERIFY(img.pixelColor(180, 6) != m_rules.colors.accent);
    }
    void scrollBarHasNoButtons()
    {
        QScrollBar s(Qt::Vertical);
        s.setRange(0, 100);
        s.setPageStep(50);
        s.resize(m_rules.shape.scrollBarWidth, 200);
        shot(&s, "scrollbar");
        QStyleOptionSlider o;
        o.initFrom(&s);
        o.orientation = Qt::Vertical;
        o.minimum = 0;
        o.maximum = 100;
        o.pageStep = 50;
        o.sliderPosition = o.sliderValue = 0;
        const QRect slider =
            m_style->subControlRect(QStyle::CC_ScrollBar, &o, QStyle::SC_ScrollBarSlider, &s);
        QCOMPARE(slider.top(), 0);
        QVERIFY(slider.height() > 0);
    }
    void hoverTrackingIsOn()
    {
        QPushButton b;
        QSlider s;
        QLineEdit edit;
        QLabel l;
        for (QWidget *w : {static_cast<QWidget *>(&b),
                           static_cast<QWidget *>(&s),
                           static_cast<QWidget *>(&edit),
                           static_cast<QWidget *>(&l)})
            m_style->polish(w);
        QVERIFY(b.testAttribute(Qt::WA_Hover));
        QVERIFY(s.testAttribute(Qt::WA_Hover));
        QVERIFY(edit.testAttribute(Qt::WA_Hover));
        QVERIFY(!l.testAttribute(Qt::WA_Hover));
        m_style->unpolish(&b);
        QVERIFY(!b.testAttribute(Qt::WA_Hover));
    }
    void extraFamiliesRender()
    {
        QWidget w;
        auto *l = new QGridLayout(&w);
        auto *spin = new QSpinBox;
        spin->setValue(3);
        auto *dial = new QDial;
        dial->setValue(40);
        auto *grip = new QSizeGrip(&w);
        l->addWidget(spin, 0, 0);
        l->addWidget(dial, 1, 0);
        l->addWidget(grip, 2, 0);
        w.resize(200, 220);
        const QImage img = shot(&w, "extra");
        QVERIFY(!img.isNull());
        // The dial's value arc is drawn in the primary color somewhere on the widget.
        bool arc = false;
        const QRect r = dial->geometry();
        for (int y = r.top(); y < r.bottom() && !arc; ++y)
            for (int x = r.left(); x < r.right(); ++x)
                if (img.pixelColor(x, y).rgb() == m_style->theme().primary().rgb()) {
                    arc = true;
                    break;
                }
        QVERIFY(arc);
        QMainWindow mw;
        auto *dock = new QDockWidget("Dock", &mw);
        dock->setWidget(new QLabel("body"));
        mw.addDockWidget(Qt::LeftDockWidgetArea, dock);
        QVERIFY(!shot(&mw, "dock").isNull());
    }
    // A busier scene for the eye: every family a design shapes, in the states that matter.
    void scene()
    {
        QWidget w;
        auto *l = new QGridLayout(&w);
        auto *tabs = new QTabWidget;
        auto *page = new QLabel("page");
        page->setAlignment(Qt::AlignCenter);
        tabs->addTab(page, "First");
        tabs->addTab(new QLabel("two"), "Second");
        tabs->addTab(new QLabel("three"), "Third");
        auto *south = new QTabWidget;
        south->setTabPosition(QTabWidget::South);
        south->addTab(new QLabel("south"), "One");
        south->addTab(new QLabel("south"), "Two");
        auto *list = new QListWidget;
        for (int i = 0; i < 40; ++i)
            list->addItem(QString("item %1").arg(i));
        list->setCurrentRow(2);
        auto *edit = new QLineEdit("entry");
        edit->setFocus();
        auto *spin = new QSpinBox;
        auto *combo = new QComboBox;
        combo->addItems({"One", "Two"});
        auto *editable = new QComboBox;
        editable->setEditable(true);
        editable->addItem("Editable");
        auto *check = new QCheckBox("check");
        check->setChecked(true);
        auto *radio = new QRadioButton("radio");
        radio->setChecked(true);
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setValue(40);
        auto *bar = new QProgressBar;
        bar->setValue(60);
        auto *def = new QPushButton("default");
        def->setDefault(true);
        auto *off = new QPushButton("disabled");
        off->setEnabled(false);
        auto *group = new QGroupBox("group");
        auto *gl = new QVBoxLayout(group);
        gl->addWidget(new QCheckBox("inside"));
        l->addWidget(tabs, 0, 0, 1, 2);
        l->addWidget(south, 0, 2, 1, 2);
        l->addWidget(list, 1, 0, 3, 2);
        l->addWidget(edit, 1, 2);
        l->addWidget(spin, 1, 3);
        l->addWidget(combo, 2, 2);
        l->addWidget(editable, 2, 3);
        l->addWidget(check, 3, 2);
        l->addWidget(radio, 3, 3);
        l->addWidget(def, 4, 0);
        l->addWidget(off, 4, 1);
        l->addWidget(slider, 4, 2);
        l->addWidget(bar, 4, 3);
        l->addWidget(group, 5, 0, 1, 4);
        w.resize(560, 520);
        w.setStyle(m_style); // before show, so the layout already uses the style's metrics
        w.setPalette(m_style->theme().palette());
        for (QWidget *c : w.findChildren<QWidget *>())
            c->setStyle(m_style);
        w.show();
        w.activateWindow(); // focus is only drawn in an active window
        QVERIFY(QTest::qWaitForWindowActive(&w));
        edit->setFocus();
        const QImage img = shot(&w, "scene");
        QVERIFY(!img.isNull());
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            img.scaled(img.size() * 2, Qt::KeepAspectRatio, Qt::FastTransformation)
                .save(QString::fromLocal8Bit(dir) + "/scene-big.png");
    }
    // A focus ring surrounds the whole check box (not just its label), with room to spare.
    void checkBoxRingSurroundsTheControl()
    {
        QCheckBox c("check");
        c.setStyle(m_style);
        c.setPalette(m_style->theme().palette());
        c.show();
        c.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&c));
        const QColor ring = m_style->theme().focus();
        const int mid = c.height() / 2;
        c.clearFocus();
        QVERIFY(c.grab().toImage().pixelColor(0, mid) != ring);
        c.setFocus(Qt::TabFocusReason);
        c.window()->setAttribute(Qt::WA_KeyboardFocusChange);
        const QImage img = c.grab().toImage();
        QCOMPARE(img.pixelColor(0, mid), ring);
        QCOMPARE(img.pixelColor(c.width() - 1, mid), ring);
        // The indicator keeps clear of the ring.
        const int room = m_rules.shape.focusWidth + 2;
        QVERIFY(img.pixelColor(room - 1, mid) != ring);
    }
    // A focused slider rings its knob, not the whole trough.
    void sliderRingIsOnTheKnob()
    {
        QSlider s(Qt::Horizontal);
        s.setStyle(m_style);
        s.setPalette(m_style->theme().palette());
        s.resize(200, 30);
        s.show();
        s.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&s));
        s.setFocus(Qt::TabFocusReason);
        s.window()->setAttribute(Qt::WA_KeyboardFocusChange);
        const QImage img = s.grab().toImage();
        const QColor ring = m_style->theme().focus();
        QStyleOptionSlider opt;
        opt.initFrom(&s);
        opt.orientation = Qt::Horizontal;
        opt.maximum = s.maximum();
        opt.minimum = s.minimum();
        opt.sliderPosition = opt.sliderValue = s.value();
        const QRect handle =
            m_style->subControlRect(QStyle::CC_Slider, &opt, QStyle::SC_SliderHandle, &s);
        // The knob's left edge is the ring; the trough's far end is not.
        QCOMPARE(img.pixelColor(handle.left() + 1, handle.center().y()), ring);
        QVERIFY(img.pixelColor(s.width() - 2, handle.center().y()) != ring);
    }
    // The filled part of a slider runs from its minimum to the knob: from the bottom of a
    // vertical slider (which Qt marks upsideDown), from the right of an inverted horizontal one.
    void sliderFillRunsFromTheMinimum()
    {
        const QColor primary = m_style->theme().primary();
        const auto sample = [&](Qt::Orientation orient, bool inverted) {
            QSlider s(orient);
            s.setStyle(m_style);
            s.setPalette(m_style->theme().palette());
            s.setInvertedAppearance(inverted);
            s.setValue(25);
            if (orient == Qt::Vertical)
                s.resize(24, 200);
            else
                s.resize(200, 24);
            const QImage img = s.grab().toImage();
            QStyleOptionSlider o;
            o.initFrom(&s);
            o.orientation = orient;
            o.minimum = s.minimum();
            o.maximum = s.maximum();
            o.sliderPosition = o.sliderValue = s.value();
            o.upsideDown = orient == Qt::Horizontal ? inverted : !inverted;
            const QRect h =
                m_style->subControlRect(QStyle::CC_Slider, &o, QStyle::SC_SliderHandle, &s);
            const auto at = [&](int dx, int dy) {
                return img.pixelColor(h.center().x() + dx, h.center().y() + dy);
            };
            return orient == Qt::Vertical ? std::pair(at(0, -30), at(0, 30))
                                          : std::pair(at(-30, 0), at(30, 0));
        };
        // (before the knob, after the knob) on the groove's line
        auto v = sample(Qt::Vertical, false);
        QVERIFY(v.first != primary);
        QCOMPARE(v.second, primary);
        auto h = sample(Qt::Horizontal, false);
        QCOMPARE(h.first, primary);
        QVERIFY(h.second != primary);
        auto hi = sample(Qt::Horizontal, true);
        QVERIFY(hi.first != primary);
        QCOMPARE(hi.second, primary);
    }
    // The pointer over a slider (or dragging it) moves the knob's look only, and only when it is
    // on the knob: the unfilled trough keeps its colour, so it never looks filled by hover.
    void sliderHoverLeavesTheTroughAlone()
    {
        Rules rules = m_rules;
        rules.colors.control.insert(QStringLiteral("track"), QColor("#0e0d0d"));
        rules.colors.control.insert(QStringLiteral("trackHover"), QColor("#3a6a3a"));
        rules.state.pointerHover = true;
        RiceStyle style(rules);
        QSlider s(Qt::Horizontal);
        s.setStyle(&style);
        s.setPalette(style.theme().palette());
        s.setValue(20);
        s.resize(200, 24);
        QStyleOptionSlider base;
        base.initFrom(&s);
        base.orientation = Qt::Horizontal;
        base.minimum = s.minimum();
        base.maximum = s.maximum();
        base.sliderPosition = base.sliderValue = s.value();
        base.subControls = QStyle::SC_SliderGroove | QStyle::SC_SliderHandle;
        base.state |= QStyle::State_Enabled;
        const QRect handle =
            style.subControlRect(QStyle::CC_Slider, &base, QStyle::SC_SliderHandle, &s);
        const auto paint = [&](bool hover, QStyle::SubControl active) {
            QStyleOptionSlider o = base;
            o.activeSubControls = active;
            if (hover)
                o.state |= QStyle::State_MouseOver;
            else
                o.state &= ~QStyle::State_MouseOver;
            QImage img(s.size(), QImage::Format_ARGB32);
            img.fill(Qt::transparent);
            QPainter p(&img);
            style.drawComplexControl(QStyle::CC_Slider, &o, &p, &s);
            return img;
        };
        const QImage rest = paint(false, QStyle::SC_None);
        const QImage overTrough = paint(true, QStyle::SC_SliderGroove);
        const QImage overKnob = paint(true, QStyle::SC_SliderHandle);
        const QPoint trough(150, handle.center().y()); // far from the knob, in the unfilled part
        QVERIFY(rest.pixelColor(trough).alpha() > 0);
        QCOMPARE(overTrough.pixelColor(trough), rest.pixelColor(trough));
        QCOMPARE(overKnob.pixelColor(trough), rest.pixelColor(trough));
        // The knob answers only to the pointer on it.
        QCOMPARE(overTrough.pixelColor(handle.center()), rest.pixelColor(handle.center()));
        QVERIFY(overKnob.pixelColor(handle.center()) != rest.pixelColor(handle.center()));
    }
    // Tick marks stand on the side(s) the slider asks for, one per interval, and nowhere else.
    void sliderDrawsItsTicks()
    {
        const QColor ink = m_style->theme().border();
        const auto count = [&](QSlider::TickPosition pos, bool below) {
            QSlider s(Qt::Horizontal);
            s.setStyle(m_style);
            s.setPalette(m_style->theme().palette());
            s.setTickPosition(pos);
            s.setTickInterval(10);
            s.resize(260, s.sizeHint().height());
            const QImage img = s.grab().toImage();
            QStyleOptionSlider o;
            o.initFrom(&s);
            o.orientation = Qt::Horizontal;
            o.minimum = s.minimum();
            o.maximum = s.maximum();
            o.tickPosition = pos;
            const QRect h =
                m_style->subControlRect(QStyle::CC_Slider, &o, QStyle::SC_SliderHandle, &s);
            const int y = below ? h.bottom() + 3 : h.top() - 3;
            int marks = 0;
            bool inside = false;
            for (int x = 0; x < img.width(); ++x) {
                const bool on = img.pixelColor(x, y) == ink;
                marks += on && !inside;
                inside = on;
            }
            return marks;
        };
        QCOMPARE(count(QSlider::TicksBelow, true), 11); // 0, 10 .. 90 and the end, 99
        QCOMPARE(count(QSlider::TicksBelow, false), 0);
        QCOMPARE(count(QSlider::TicksAbove, false), 11);
        QCOMPARE(count(QSlider::TicksAbove, true), 0);
        QCOMPARE(count(QSlider::NoTicks, true), 0);
    }
    // The current tab shows a ring inside itself when the bar has focus.
    // A tab, like a button, shows keyboard focus once: its own border turns to the focus colour,
    // and the inset ring is not drawn a second time inside it.
    void focusedTabHasOneOutline()
    {
        QTabBar bar;
        bar.addTab("one");
        bar.addTab("two");
        bar.setStyle(m_style);
        bar.setPalette(m_style->theme().palette());
        bar.show();
        bar.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&bar));
        bar.setFocus(Qt::TabFocusReason);
        bar.window()->setAttribute(Qt::WA_KeyboardFocusChange);
        const QImage img = bar.grab().toImage();
        const QRect tab = bar.tabRect(0);
        const QColor ring = m_style->theme().focus();
        QVERIFY(img.pixelColor(tab.left(), tab.center().y()) == ring ||
                img.pixelColor(tab.left() + 1, tab.center().y()) == ring); // the border
        for (int d = 3; d <= 5; ++d) {                                     // inside it
            QVERIFY(img.pixelColor(tab.left() + d, tab.center().y()) != ring);
            QVERIFY(img.pixelColor(tab.center().x(), tab.top() + d) != ring);
        }
    }
    void focusedButtonHasOneOutline()
    {
        QPushButton b("button");
        b.setStyle(m_style);
        b.setPalette(m_style->theme().palette());
        b.resize(120, 34);
        b.show();
        b.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&b));
        b.setFocus(Qt::TabFocusReason);
        b.window()->setAttribute(Qt::WA_KeyboardFocusChange);
        const QImage img = b.grab().toImage();
        const QColor ring = m_style->theme().focus();
        const int y = b.height() / 2;
        QVERIFY(img.pixelColor(0, y) == ring || img.pixelColor(1, y) == ring); // the border
        for (int d = 3; d <= 5; ++d)
            QVERIFY(img.pixelColor(d, y) != ring);
    }
    // The current row of a focused list is its fill: no frame round the cell's text on top of
    // the selected row.
    void focusedRowHasNoFrame()
    {
        QListWidget list;
        list.addItems({"alpha", "beta", "gamma"});
        list.setStyle(m_style);
        list.setPalette(m_style->theme().palette());
        list.resize(160, 120);
        list.show();
        list.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&list));
        list.setCurrentRow(1);
        list.setFocus(Qt::TabFocusReason);
        const QRect row = list.visualItemRect(list.item(1));
        const QColor ring = m_style->theme().focus();
        const QImage img = list.grab().toImage();
        for (int x = row.left(); x < row.right(); ++x) {
            QVERIFY(img.pixelColor(x, row.top() + 1) != ring);
            QVERIFY(img.pixelColor(x, row.bottom() - 1) != ring);
        }
    }
    // QCommonStyle's arrow icons are black bitmaps: on a dark window the calendar's month buttons
    // could not be seen. They follow the palette's button text, at any size.
    void arrowIconsFollowThePalette()
    {
        QPalette pal = m_style->theme().palette();
        pal.setColor(QPalette::ButtonText, QColor("#336699"));
        QStyleOption opt;
        opt.palette = pal;
        for (auto sp : {QStyle::SP_ArrowLeft,
                        QStyle::SP_ArrowRight,
                        QStyle::SP_ArrowUp,
                        QStyle::SP_ArrowDown,
                        QStyle::SP_ArrowBack,
                        QStyle::SP_ArrowForward}) {
            const QIcon icon = m_style->standardIcon(sp, &opt, nullptr);
            for (int side : {16, 48}) {
                const QImage img =
                    icon.pixmap(side).toImage().convertToFormat(QImage::Format_ARGB32);
                bool ink = false;
                for (int y = 0; y < img.height(); ++y)
                    for (int x = 0; x < img.width(); ++x)
                        if (qAlpha(img.pixel(x, y)) == 255) {
                            QCOMPARE(img.pixelColor(x, y), QColor("#336699"));
                            ink = true;
                        }
                QVERIFY(ink);
                QCOMPARE(img.pixelColor(0, 0).alpha(), 0); // transparent round the glyph
            }
        }
        // Other standard icons stay QCommonStyle's.
        QVERIFY(!m_style->standardIcon(QStyle::SP_DirIcon, &opt, nullptr).isNull());
    }
    // A tool box row: flat on the tool box's own panel at rest, the tonal container when it is the
    // open page.
    void toolBoxTabShowsTheOpenPage()
    {
        QToolBox box;
        box.addItem(new QLabel("one"), "One");
        box.addItem(new QLabel("two"), "Two");
        box.resize(220, 200);
        const QImage img = shot(&box, "toolbox");
        auto buttons = box.findChildren<QAbstractButton *>();
        QVERIFY(buttons.size() >= 2);
        std::sort(buttons.begin(), buttons.end(), [&](QAbstractButton *a, QAbstractButton *b) {
            return a->mapTo(&box, QPoint()).y() < b->mapTo(&box, QPoint()).y();
        });
        // Page one is open, page two is not.
        const auto at = [&](QAbstractButton *b) {
            return img.pixelColor(b->mapTo(&box, QPoint(b->width() - 4, 2)));
        };
        const QColor open = at(buttons[0]), closed = at(buttons[1]);
        // Compared as pixels: a colour from the theme may carry a different colour spec.
        QCOMPARE(open.rgba(), m_style->theme().container().rgba());
        QCOMPARE(closed.rgba(), box.palette().color(box.backgroundRole()).rgba());
    }
    // The table's grid line is the design's rule colour.
    // A table grid is a divider: softer than the rule colour, which is a header's single line.
    void tableGridUsesTheDivider()
    {
        QTableWidget t(2, 2);
        t.setStyle(m_style);
        const Theme &th = m_style->theme();
        const QColor grid = QColor::fromRgba(
            m_style->styleHint(QStyle::SH_Table_GridLineColor, nullptr, &t, nullptr));
        QCOMPARE(grid.rgba(), th.divider().rgba());
        if (!th.role("borderSubtle", QColor()).isValid())
            QVERIFY(th.contrast(grid, th.palette().color(QPalette::Window)) <
                    th.contrast(th.role("borderRule", th.border()),
                                th.palette().color(QPalette::Window)));
    }
    // A group box keeps its frame where controls rest without a border.
    void groupBoxKeepsItsFrame()
    {
        QTemporaryFile f;
        QVERIFY(f.open());
        f.write("[Control.outline]\nrestBorder=none\n");
        f.close();
        RiceStyle style(Rules::loadFrom(f.fileName()));
        QGroupBox g("title");
        g.setStyle(&style);
        g.setPalette(style.theme().palette());
        g.resize(120, 80);
        const QImage img = g.grab().toImage();
        const QColor edge = img.pixelColor(img.width() / 2, img.height() - 1);
        QCOMPARE(edge.rgb(), style.theme().divider().rgb());
        QVERIFY(edge.rgb() != style.theme().palette().color(QPalette::Window).rgb());
    }
    // An unchecked box has to be seen where controls rest without a border.
    void uncheckedIndicatorKeepsItsEdge()
    {
        QTemporaryFile f;
        QVERIFY(f.open());
        f.write("[Control.outline]\nrestBorder=none\n");
        f.close();
        RiceStyle style(Rules::loadFrom(f.fileName()));
        for (const bool radio : {false, true}) {
            QCheckBox cb("x");
            QRadioButton rb("x");
            QAbstractButton *b = radio ? static_cast<QAbstractButton *>(&rb) : &cb;
            b->setStyle(&style);
            b->setPalette(style.theme().palette());
            b->resize(b->sizeHint());
            QStyleOptionButton opt;
            opt.initFrom(b);
            const QRect box = style.subElementRect(
                radio ? QStyle::SE_RadioButtonIndicator : QStyle::SE_CheckBoxIndicator, &opt, b);
            const QImage img = b->grab().toImage();
            // The ring room sits round the box: the edge is the first mark along the middle row
            // (anti-aliased, so within a few levels of the border colour).
            const QColor want = style.theme().border();
            bool seen = false;
            for (int x = box.left(); x < box.center().x() && !seen; ++x) {
                const QColor c = img.pixelColor(x, box.center().y());
                seen = qAbs(c.red() - want.red()) < 16 && qAbs(c.green() - want.green()) < 16 &&
                       qAbs(c.blue() - want.blue()) < 16;
            }
            QVERIFY(seen);
        }
    }
    // A radio button's outline follows [Shape.radio]: a radius of half its box or more is a circle,
    // 0 a square. Nothing in the painter fixes the shape.
    void radioShapeFollowsTheDesign()
    {
        for (const bool circle : {true, false}) {
            // A config's family block shapes the design it is applied to.
            qputenv("RICE_QT6_DESIGN_PATH", RICE_SOURCE_DIR "/data/designs/soft.ini");
            RiceStyle style(Rules::fromIni(Ini::parse(circle ? "[Shape.radio]\nRadius=100px\n"
                                                             : "[Shape.radio]\nRadius=0px\n")));
            qunsetenv("RICE_QT6_DESIGN_PATH");
            QRadioButton rb("x");
            rb.setStyle(&style);
            rb.setPalette(style.theme().palette());
            rb.resize(rb.sizeHint());
            const QImage img = rb.grab().toImage();
            const QColor bg = img.pixelColor(0, 0);
            const auto marked = [&](int x, int y) {
                const QColor c = img.pixelColor(x, y);
                return qAbs(c.red() - bg.red()) + qAbs(c.green() - bg.green()) +
                           qAbs(c.blue() - bg.blue()) >
                       48;
            };
            QStyleOptionButton opt;
            opt.initFrom(&rb);
            const QRect box = style.subElementRect(QStyle::SE_RadioButtonIndicator, &opt, &rb);
            int left = -1, top = -1;
            for (int x = box.left(); x < box.center().x() && left < 0; ++x)
                left = marked(x, box.center().y()) ? x : -1;
            for (int y = box.top(); y < box.center().y() && top < 0; ++y)
                top = marked(box.center().x(), y) ? y : -1;
            QVERIFY(left >= 0 && top >= 0);
            // The corner of the outline's bounding square: bare for a circle, inked for a square.
            QCOMPARE(marked(left, top), !circle);
        }
    }
    // A checked radio button's dot has the ring's shape at its own size: a square radio holds a
    // square dot, a round one a round dot.
    void radioDotFollowsTheDesign()
    {
        for (const bool circle : {true, false}) {
            qputenv("RICE_QT6_DESIGN_PATH", RICE_SOURCE_DIR "/data/designs/soft.ini");
            RiceStyle style(Rules::fromIni(
                Ini::parse(circle ? "[Shape]\nIndicatorSize=40\n[Shape.radio]\nRadius=100px\n"
                                  : "[Shape]\nIndicatorSize=40\n[Shape.radio]\nRadius=0px\n")));
            qunsetenv("RICE_QT6_DESIGN_PATH");
            QRadioButton rb("x");
            rb.setChecked(true);
            rb.setStyle(&style);
            rb.setPalette(style.theme().palette());
            rb.resize(rb.sizeHint());
            const QImage img = rb.grab().toImage();
            QStyleOptionButton opt;
            opt.initFrom(&rb);
            const QRect box = style.subElementRect(QStyle::SE_RadioButtonIndicator, &opt, &rb);
            const QPoint mid = box.center();
            const QColor ink = img.pixelColor(mid);
            const auto inked = [&](int x, int y) {
                const QColor c = img.pixelColor(x, y);
                return qAbs(c.red() - ink.red()) + qAbs(c.green() - ink.green()) +
                           qAbs(c.blue() - ink.blue()) <=
                       48;
            };
            int left = mid.x(), top = mid.y();
            while (inked(left - 1, mid.y()))
                --left;
            while (inked(mid.x(), top - 1))
                --top;
            // The dot is a part of the ring, not all of it.
            QVERIFY(left > box.left() + 2 && top > box.top() + 2);
            // The corner of the dot's bounding square: bare for a circle, inked for a square.
            QCOMPARE(inked(left, top), !circle);
        }
    }
    // A row of the combo box's pop-up list is at least the design's control height tall; a list
    // view of the application's own keeps its rows.
    void comboListRowKeepsTheControlHeight()
    {
        RiceStyle style(Rules::fromIni(Ini::parse("[Shape]\nControlHeight=40\n")));
        QComboBox combo;
        combo.addItem("One");
        QListView list;
        QStyleOptionViewItem opt;
        const QSize content(60, 16);
        QCOMPARE(
            style.sizeFromContents(QStyle::CT_ItemViewItem, &opt, content, combo.view()).height(),
            40);
        QVERIFY(style.sizeFromContents(QStyle::CT_ItemViewItem, &opt, content, &list).height() <
                40);
    }
    // A row of the combo box's list (a styled delegate, which asks the style) is at least the
    // design's control height tall; under another style it keeps Qt's own.
    void comboListDelegateKeepsTheControlHeight()
    {
        RiceStyle style(Rules::fromIni(Ini::parse("[Shape]\nControlHeight=40\n")));
        QComboBox combo;
        combo.addItems({"One", "Two"});
        combo.setStyle(&style);
        combo.view()->setStyle(&style); // the list is a window: it takes the application's style
        combo.ensurePolished();
        QCOMPARE(combo.view()->sizeHintForRow(0), 40);
        combo.view()->setStyle(nullptr);
        QVERIFY(combo.view()->sizeHintForRow(0) < 40);
    }
    // A menu row is at least the design's control height tall (the Quick menu item's rule), and
    // grows with its content beyond that.
    void menuRowKeepsTheControlHeight()
    {
        RiceStyle style(Rules::fromIni(Ini::parse("[Shape]\nControlHeight=40\n")));
        QStyleOptionMenuItem opt;
        opt.menuItemType = QStyleOptionMenuItem::Normal;
        opt.text = "Open";
        opt.fontMetrics = QFontMetrics(QFont());
        QCOMPARE(style.sizeFromContents(QStyle::CT_MenuItem, &opt, QSize(), nullptr).height(), 40);
        RiceStyle tall(Rules::fromIni(Ini::parse("[Shape]\nControlHeight=4\n")));
        QVERIFY(tall.sizeFromContents(QStyle::CT_MenuItem, &opt, QSize(), nullptr).height() >
                opt.fontMetrics.height());
    }
    // A menu parts from what lies behind it: a lifted fill and an edge, also where controls rest
    // without a border.
    void menuPartsFromTheBackground()
    {
        QTemporaryFile f;
        QVERIFY(f.open());
        f.write("[Control.outline]\nrestBorder=none\n");
        f.close();
        RiceStyle style(Rules::loadFrom(f.fileName()));
        QMenu menu;
        menu.setStyle(&style);
        menu.setPalette(style.theme().palette());
        menu.addAction("One");
        menu.addAction("Two");
        const QImage img = menu.grab().toImage();
        const QColor window = style.theme().palette().color(QPalette::Window);
        QCOMPARE(img.pixelColor(0, img.height() / 2).rgb(), style.theme().border().rgb());
        QVERIFY(img.pixelColor(0, img.height() / 2).rgb() != window.rgb());
        QCOMPARE(img.pixelColor(img.width() - 3, 3).rgb(),
                 style.theme().paintColor(QStringLiteral("@elevated")).rgb());
    }
    // An icon and a text side by side keep the design's spacing between them.
    void iconAndTextAreSpaced()
    {
        QPixmap red(16, 16);
        red.fill(Qt::red);
        QPushButton b(QIcon(red), "Open file");
        b.setStyle(m_style);
        b.setPalette(m_style->theme().palette());
        b.setIconSize(QSize(16, 16));
        const int gap = m_style->theme().rules().shape.spacing;
        // The hint keeps room for the gap: a button of the icon alone and one of the text alone,
        // side by side with the gap, are no wider than the pair.
        QPushButton icon(QIcon(red), "");
        QPushButton text("Open file");
        for (auto *w : {&icon, &text}) {
            w->setStyle(m_style);
            w->setIconSize(QSize(16, 16));
        }
        const int content = 16 + text.fontMetrics().horizontalAdvance("Open file") + gap;
        const Rules::Shape &s = m_style->theme().rules().shape;
        QVERIFY(b.sizeHint().width() >= content + 2 * (s.padding + s.borderWidth));
        b.resize(b.sizeHint().width() + 40, b.sizeHint().height());
        const QImage img = b.grab().toImage();
        const int y = img.height() / 2;
        int right = -1;
        for (int x = img.width() - 1; x >= 0 && right < 0; --x)
            if (img.pixelColor(x, y) == QColor(Qt::red))
                right = x;
        QVERIFY(right > 0);
        const QRgb fill = img.pixel(right + 1, 2);
        int next = -1;
        for (int x = right + 1; x < img.width() && next < 0; ++x)
            for (int yy = 2; yy < img.height() - 2; ++yy)
                if (img.pixel(x, yy) != fill) {
                    next = x;
                    break;
                }
        QVERIFY(next > 0);
        QVERIFY2(next - right - 1 >= gap, qPrintable(QString::number(next - right - 1)));
    }
    // A tool button that opens its menu on a press keeps its label clear of the arrow.
    void instantPopupArrowHasRoom()
    {
        QMenu menu;
        menu.addAction("One");
        QToolButton plain;
        plain.setText("Instant");
        plain.setStyle(m_style);
        QToolButton withMenu;
        withMenu.setText("Instant");
        withMenu.setMenu(&menu);
        withMenu.setPopupMode(QToolButton::InstantPopup);
        withMenu.setStyle(m_style);
        QVERIFY(withMenu.sizeHint().width() - plain.sizeHint().width() >=
                7 + m_style->theme().rules().shape.spacing);
    }
    // The items of a menu with icons or checks share the label column, marked or not.
    void menuLabelsShareAColumn()
    {
        QStyleOptionMenuItem plain;
        plain.text = "Save";
        plain.menuHasCheckableItems = false; // the option's default is true
        QStyleOptionMenuItem shared = plain;
        shared.maxIconWidth = 20;
        const QSize a = m_style->sizeFromContents(QStyle::CT_MenuItem, &plain, QSize(), nullptr);
        const QSize b = m_style->sizeFromContents(QStyle::CT_MenuItem, &shared, QSize(), nullptr);
        const Rules::Shape &s = m_style->theme().rules().shape;
        QCOMPARE(b.width() - a.width(), s.indicatorSize + s.spacing);
    }
    // An editable combo box has a seam in front of its arrow, as a spin box has.
    void editableComboArrowSitsBehindASeam()
    {
        QComboBox box;
        box.setEditable(true);
        box.addItem("one");
        box.setStyle(m_style);
        box.setPalette(m_style->theme().palette());
        box.resize(160, 30);
        box.show();
        QStyleOptionComboBox opt;
        opt.initFrom(&box);
        opt.editable = true;
        opt.frame = true;
        const QRect arrow =
            m_style->subControlRect(QStyle::CC_ComboBox, &opt, QStyle::SC_ComboBoxArrow, &box);
        const QImage img = box.grab().toImage();
        QCOMPARE(img.pixelColor(arrow.left(), box.height() / 2), m_style->theme().border());
        QVERIFY(img.pixelColor(arrow.left() - 3, box.height() / 2) != m_style->theme().border());
        // The editor keeps clear of the seam.
        const QRect field =
            m_style->subControlRect(QStyle::CC_ComboBox, &opt, QStyle::SC_ComboBoxEditField, &box);
        QVERIFY(field.right() < arrow.left() - 1);
    }
    // A popup menu with every kind of entry, for the eye.
    void menuScene()
    {
        QMenu menu;
        menu.setStyle(m_style);
        menu.setPalette(m_style->theme().palette());
        menu.addAction("Open");
        auto *checked = menu.addAction("Checked");
        checked->setCheckable(true);
        checked->setChecked(true);
        menu.addAction("Disabled")->setEnabled(false);
        menu.addSeparator();
        menu.addAction("Save\tCtrl+S");
        menu.addMenu("Submenu")->addAction("Inner");
        menu.show();
        menu.setActiveAction(menu.actions().at(1));
        const QImage img = menu.grab().toImage();
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            img.scaled(img.size() * 3, Qt::KeepAspectRatio, Qt::FastTransformation)
                .save(QString::fromLocal8Bit(dir) + "/menu-big.png");
        QVERIFY(!img.isNull());
    }
    // The same controls at a large and at a small font, for the eye: nothing may clip.
    void fontSizes()
    {
        QImage out;
        for (int pt : {8, 18}) {
            QWidget w;
            auto *l = new QVBoxLayout(&w);
            auto *tabs = new QTabBar;
            tabs->addTab("Tab one");
            tabs->addTab("Tab two");
            auto *combo = new QComboBox;
            combo->addItem("Combo");
            auto *edit = new QComboBox;
            edit->setEditable(true);
            edit->addItem("Editable");
            auto *spin = new QSpinBox;
            auto *check = new QCheckBox("Check box");
            auto *radio = new QRadioButton("Radio button");
            for (QWidget *it : QList<QWidget *>{new QPushButton("Button"),
                                                new QLineEdit("Entry"),
                                                combo,
                                                edit,
                                                spin,
                                                check,
                                                radio,
                                                tabs})
                l->addWidget(it);
            QFont f = w.font();
            f.setPointSize(pt);
            w.setFont(f);
            w.setStyle(m_style);
            w.setPalette(m_style->theme().palette());
            for (QWidget *c : w.findChildren<QWidget *>()) {
                c->setStyle(m_style);
                c->setFont(f);
            }
            w.show();
            const QImage img = w.grab().toImage().convertToFormat(QImage::Format_ARGB32);
            QImage next(out.width() + img.width() + 8,
                        qMax(out.height(), img.height()),
                        QImage::Format_ARGB32);
            next.fill(m_style->theme().palette().color(QPalette::Window));
            QPainter p(&next);
            p.drawImage(0, 0, out);
            p.drawImage(out.width() + (out.isNull() ? 0 : 8), 0, img);
            p.end();
            out = next;
        }
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            out.save(QString::fromLocal8Bit(dir) + "/fonts.png");
        QVERIFY(!out.isNull());
    }
    // Tool buttons, a tree with its header, group boxes and a disabled set, for the eye.
    void viewsScene()
    {
        QWidget w;
        auto *l = new QGridLayout(&w);
        auto *bar = new QToolBar;
        bar->addAction(QIcon::fromTheme("document-open"), "Open");
        auto *on = bar->addAction(QIcon::fromTheme("document-save"), "Save");
        on->setCheckable(true);
        on->setChecked(true);
        bar->addSeparator();
        bar->addAction("Text only");
        bar->addAction("Off")->setEnabled(false);
        auto *tree = new QTreeWidget;
        tree->setHeaderLabels({"Name", "Size"});
        auto *a = new QTreeWidgetItem(tree, QStringList{"alpha", "1"});
        new QTreeWidgetItem(a, QStringList{"child", "2"});
        new QTreeWidgetItem(tree, QStringList{"beta", "3"});
        a->setExpanded(true);
        tree->setCurrentItem(a);
        tree->setMaximumHeight(130);
        auto *group = new QGroupBox("Group");
        auto *gl = new QVBoxLayout(group);
        gl->addWidget(new QCheckBox("inside"));
        auto *cgroup = new QGroupBox("Checkable");
        cgroup->setCheckable(true);
        auto *cl = new QVBoxLayout(cgroup);
        cl->addWidget(new QPushButton("inside"));
        auto *off = new QWidget;
        auto *ol = new QVBoxLayout(off);
        ol->addWidget(new QPushButton("Disabled button"));
        ol->addWidget(new QLineEdit("Disabled entry"));
        auto *dc = new QCheckBox("Disabled check");
        dc->setChecked(true);
        ol->addWidget(dc);
        auto *ds = new QSlider(Qt::Horizontal);
        ds->setValue(40);
        ol->addWidget(ds);
        auto *dcombo = new QComboBox;
        dcombo->addItem("Disabled combo");
        ol->addWidget(dcombo);
        off->setEnabled(false);
        l->addWidget(bar, 0, 0, 1, 2);
        l->addWidget(tree, 1, 0, 1, 2);
        l->addWidget(group, 2, 0);
        l->addWidget(cgroup, 2, 1);
        l->addWidget(off, 3, 0, 1, 2);
        w.setStyle(m_style);
        w.setPalette(m_style->theme().palette());
        for (QWidget *c : w.findChildren<QWidget *>())
            c->setStyle(m_style);
        w.show();
        const QImage img = w.grab().toImage();
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            img.scaled(img.size() * 2, Qt::KeepAspectRatio, Qt::FastTransformation)
                .save(QString::fromLocal8Bit(dir) + "/views-big.png");
        QVERIFY(!img.isNull());
    }
    // A disabled checked box is the fill dimmed into the window, not (almost) the live accent.
    void disabledCheckedBoxIsDimmed()
    {
        QCheckBox c("x");
        c.setChecked(true);
        c.setEnabled(false);
        c.resize(80, 24);
        const QImage img = shot(&c, "checkbox-disabled");
        const int room = m_rules.shape.focusWidth > 0 ? m_rules.shape.focusWidth + 2 : 0;
        const Theme &t = m_style->theme();
        const QColor got = img.pixelColor(room + 2, 24 / 2 - m_rules.shape.indicatorSize / 2 + 2);
        QCOMPARE(got.rgb(), t.disabledStrong(t.primary()).rgb());
        QVERIFY(got.rgb() != t.primary().rgb());
    }
    // With whole rows selected, the highlight runs unbroken across the columns of a row.
    void selectedRowHasNoGapBetweenColumns()
    {
        QTreeWidget tree;
        tree.setColumnCount(2);
        tree.setRootIsDecorated(false);
        new QTreeWidgetItem(&tree, QStringList{"alpha", "1"});
        new QTreeWidgetItem(&tree, QStringList{"beta", "2"});
        tree.setStyle(m_style);
        tree.setPalette(m_style->theme().palette());
        tree.viewport()->setStyle(m_style);
        tree.resize(260, 120);
        tree.setCurrentItem(tree.topLevelItem(0));
        tree.show();
        const QImage img = tree.grab().toImage();
        const QRect row = tree.visualRect(tree.model()->index(0, 0));
        const int x = tree.header()->sectionViewportPosition(1) + tree.viewport()->x();
        // The top edge of the row: where a rounded end would cut the highlight away.
        const int y = row.top() + tree.viewport()->y();
        const QColor sel = m_style->theme().palette().color(QPalette::Highlight);
        for (int dx = -2; dx <= 1; ++dx)
            QCOMPARE(img.pixelColor(x + dx, y).rgb(), sel.rgb());
    }
    // Each focusable control in turn with keyboard focus, one crop each, for the eye.
    void focusRings()
    {
        QWidget w;
        auto *l = new QGridLayout(&w);
        QList<QWidget *> items;
        auto *tabs = new QTabBar;
        tabs->addTab("one");
        tabs->addTab("two");
        items << new QPushButton("button") << new QCheckBox("check") << new QRadioButton("radio")
              << new QSlider(Qt::Horizontal) << tabs << new QToolButton << new QLineEdit("entry");
        items[1]->setProperty("checked", true);
        int row = 0;
        for (QWidget *it : items)
            l->addWidget(it, row++, 0);
        w.setStyle(m_style);
        w.setPalette(m_style->theme().palette());
        for (QWidget *c : w.findChildren<QWidget *>())
            c->setStyle(m_style);
        w.show();
        w.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QImage strip(w.width() * 2, 0, QImage::Format_ARGB32);
        QList<QImage> crops;
        for (QWidget *it : items) {
            it->setFocus(Qt::TabFocusReason);
            it->window()->setAttribute(Qt::WA_KeyboardFocusChange);
            const QImage full = w.grab().toImage().convertToFormat(QImage::Format_ARGB32);
            crops << full.copy(it->geometry().adjusted(-6, -6, 6, 6));
        }
        int h = 0;
        for (const QImage &c : crops)
            h += c.height();
        QImage out(crops[0].width(), h, QImage::Format_ARGB32);
        out.fill(m_style->theme().palette().color(QPalette::Window));
        QPainter p(&out);
        int y = 0;
        for (const QImage &c : crops) {
            p.drawImage(0, y, c);
            y += c.height();
        }
        p.end();
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            out.scaled(out.size() * 2, Qt::KeepAspectRatio, Qt::FastTransformation)
                .save(QString::fromLocal8Bit(dir) + "/focus-big.png");
        QVERIFY(!out.isNull());
    }

    void gallery()
    {
        QWidget w;
        auto *l = new QGridLayout(&w);
        auto *combo = new QComboBox;
        combo->addItems({"One", "Two"});
        auto *list = new QListWidget;
        list->addItems({"alpha", "beta", "gamma"});
        list->setCurrentRow(1);
        auto *tabs = new QTabWidget;
        tabs->addTab(new QLabel("page"), "A");
        tabs->addTab(new QLabel("page"), "B");
        auto *slider = new QSlider(Qt::Horizontal);
        slider->setValue(40);
        auto *radio = new QRadioButton("radio");
        radio->setChecked(true);
        auto *box = new QGroupBox("group");
        l->addWidget(new QLineEdit("text"), 0, 0);
        l->addWidget(new QPushButton("button"), 0, 1);
        l->addWidget(combo, 1, 0);
        l->addWidget(new QSpinBox, 1, 1);
        l->addWidget(list, 2, 0);
        l->addWidget(tabs, 2, 1);
        l->addWidget(slider, 3, 0);
        l->addWidget(radio, 3, 1);
        l->addWidget(box, 4, 0);
        l->addWidget(new QToolButton, 4, 1);
        w.resize(420, 520);
        const QImage img = shot(&w, "gallery");
        QVERIFY(!img.isNull());
        // A menu goes through CE_MenuItem.
        QMenu menu;
        menu.addAction("Open");
        menu.addSeparator();
        auto *chk = menu.addAction("Check");
        chk->setCheckable(true);
        chk->setChecked(true);
        menu.addMenu("Sub")->addAction("x");
        menu.setStyle(m_style);
        QVERIFY(!menu.grab().isNull());
        const QByteArray dir = qgetenv("RICE_RENDER_DIR");
        if (!dir.isEmpty())
            menu.grab().save(QString::fromLocal8Bit(dir) + "/menu.png");
    }

    void comboPopupOpensOnTheBox()
    {
        QWidget w;
        auto *l = new QVBoxLayout(&w);
        l->addSpacing(40);
        QComboBox *combo = nullptr;
        for (int i = 0; i < 3; ++i) { // current item first, middle, last
            auto *cb = new QComboBox;
            cb->addItems({"One", "Two", "Three", "Four"});
            cb->setCurrentIndex(i == 0 ? 0 : i == 1 ? 2 : 3);
            l->addWidget(cb);
            l->addSpacing(20);
            if (!combo)
                combo = cb;
        }
        w.setStyle(m_style);
        for (QWidget *c : w.findChildren<QWidget *>())
            c->setStyle(m_style);
        w.move(100, 100);
        w.show();
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        for (QComboBox *cb : w.findChildren<QComboBox *>()) {
            cb->showPopup();
            QWidget *popup = cb->findChild<QFrame *>();
            QVERIFY(popup);
            const QPoint below = cb->mapToGlobal(QPoint(0, cb->height()));
            const QPoint got = popup->mapToGlobal(QPoint(0, 0));
            QVERIFY2(qAbs(got.y() - below.y()) <= 4 && qAbs(got.x() - below.x()) <= 4,
                     qPrintable(QStringLiteral("popup at %1,%2 want %3,%4 (index %5)")
                                    .arg(got.x())
                                    .arg(got.y())
                                    .arg(below.x())
                                    .arg(below.y())
                                    .arg(cb->currentIndex())));
            cb->hidePopup();
        }
    }

    void symbolicIconFollowsTheText()
    {
        QPixmap black(16, 16);
        black.fill(Qt::black);
        QPushButton b;
        b.setIcon(QIcon(black));
        b.setIconSize(QSize(16, 16));
        b.resize(40, 32);
        const QImage img = shot(&b, "icon-button");
        const QColor want = m_style->theme().palette().color(QPalette::ButtonText);
        const QColor got = img.pixelColor(img.width() / 2, img.height() / 2);
        QCOMPARE(got.rgb(), want.rgb());
        // A coloured icon is left alone.
        QPixmap red(16, 16);
        red.fill(Qt::red);
        b.setIcon(QIcon(red));
        const QImage img2 = shot(&b, "icon-button-red");
        QCOMPARE(img2.pixelColor(img2.width() / 2, img2.height() / 2).rgb(), QColor(Qt::red).rgb());
    }

    void itemViewIconFollowsTheText()
    {
        QPixmap black(16, 16);
        black.fill(Qt::black);
        QListWidget l;
        l.setIconSize(QSize(16, 16));
        l.addItem(new QListWidgetItem(QIcon(black), QString()));
        l.resize(120, 60);
        const QImage img = shot(&l, "icon-list");
        const QRect r = l.visualItemRect(l.item(0));
        const QColor want = m_style->theme().palette().color(QPalette::Text);
        // Somewhere in the icon slot there must be text-colored pixels and no pure black.
        bool found = false, black_seen = false;
        for (int y = r.top(); y < r.bottom(); ++y)
            for (int x = r.left(); x < r.left() + 24; ++x) {
                found |= img.pixelColor(x, y).rgb() == want.rgb();
                black_seen |= img.pixelColor(x, y).rgb() == 0xff000000u;
            }
        QVERIFY(found);
        QVERIFY(!black_seen);
    }

    void selectedTabIsTheContainer()
    {
        QTabBar bar;
        bar.setTabsClosable(true);
        bar.addTab("one");
        bar.addTab("two");
        bar.setCurrentIndex(0);
        const QImage img = shot(&bar, "tabs");
        const QRect sel = bar.tabRect(0);
        const QColor px = img.pixelColor(sel.left() + 2, sel.center().y());
        QCOMPARE(px.rgb(), m_style->theme().container().rgb());
        const QRect other = bar.tabRect(1);
        QCOMPARE(img.pixelColor(other.left() + 2, other.center().y()).rgb(),
                 m_style->theme().palette().color(QPalette::Window).rgb());
    }

    void scrollBarIsOnlyItsThumb()
    {
        QScrollBar s(Qt::Vertical);
        s.setRange(0, 100);
        s.setPageStep(50);
        s.setStyle(m_style);
        s.setPalette(m_style->theme().palette());
        const int extent = m_style->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, &s);
        QCOMPARE(extent, qMax(2, m_rules.shape.scrollBarWidth / 2)); // as thick as its thumb
        s.resize(extent, 200);
        // Render onto a sentinel colour: whatever the bar leaves alone keeps it.
        const QColor sentinel(255, 0, 255);
        QImage img(s.size(), QImage::Format_ARGB32);
        img.fill(sentinel);
        s.render(&img, QPoint(), QRegion(), QWidget::RenderFlags());
        const Theme &t = m_style->theme();
        QCOMPARE(img.pixelColor(extent / 2, 10).rgb(), t.thumb(0).rgb());
        QCOMPARE(img.pixelColor(extent / 2, 190).rgb(), sentinel.rgb()); // trough: nothing painted
        QVERIFY(t.thumb(0) != t.thumb(1));
        QVERIFY(t.thumb(1) != t.thumb(2));
    }

    // Qt does not clear an opaque-painted widget before it repaints. A scroll bar paints only
    // its thumb, so left opaque it keeps every old thumb position on screen during a drag.
    void scrollBarIsNotOpaquePainted()
    {
        QScrollBar s(Qt::Vertical);
        QVERIFY(s.testAttribute(Qt::WA_OpaquePaintEvent)); // Qt's own default
        m_style->polish(&s);
        QVERIFY(!s.testAttribute(Qt::WA_OpaquePaintEvent));
        m_style->unpolish(&s);
        QVERIFY(s.testAttribute(Qt::WA_OpaquePaintEvent)); // handed back with the style
    }

    // Holding the thumb shows the producer's thumbActive, not a shade of the hover colour.
    void scrollBarHeldThumbHasItsOwnColour()
    {
        Rules rules = m_rules;
        rules.colors.control.insert(QStringLiteral("thumbActive"), QColor("#00ff88"));
        RiceStyle style(rules);
        QScrollBar s(Qt::Vertical);
        s.setRange(0, 100);
        s.setPageStep(50);
        s.setStyle(&style);
        s.setPalette(style.theme().palette());
        s.resize(style.pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, &s), 200);
        QStyleOptionSlider o;
        o.initFrom(&s);
        o.orientation = Qt::Vertical;
        o.maximum = 100;
        o.pageStep = 50;
        o.state |= QStyle::State_Enabled | QStyle::State_Sunken | QStyle::State_MouseOver;
        o.activeSubControls = QStyle::SC_ScrollBarSlider;
        QImage img(s.size(), QImage::Format_ARGB32);
        img.fill(Qt::transparent);
        QPainter p(&img);
        style.drawComplexControl(QStyle::CC_ScrollBar, &o, &p, &s);
        p.end();
        const Theme &t = style.theme();
        const QColor got = img.pixelColor(s.width() / 2, 10);
        QCOMPARE(got.rgb(), QColor("#00ff88").rgb());
        QCOMPARE(got.rgb(), t.thumb(2).rgb());
        QVERIFY(got.rgb() != t.thumb(1).rgb());
    }

    // A bar squeezed shorter than its minimum thumb (a collapsed splitter pane) used to hand
    // qBound an inverted range, which aborts the application.
    void scrollBarShorterThanItsMinimumThumbDoesNotAbort()
    {
        for (const Qt::Orientation orient : {Qt::Vertical, Qt::Horizontal}) {
            QScrollBar s(orient);
            s.setRange(0, 100);
            s.setPageStep(50);
            s.setStyle(m_style);
            s.setPalette(m_style->theme().palette());
            const int minThumb = 3 * m_rules.shape.scrollBarWidth;
            const int extent = m_style->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, &s);
            const int length = qMax(1, minThumb / 3);
            QVERIFY(length < minThumb);
            if (orient == Qt::Vertical)
                s.resize(extent, length);
            else
                s.resize(length, extent);
            QStyleOptionSlider o;
            o.initFrom(&s);
            o.orientation = orient;
            o.minimum = 0;
            o.maximum = 100;
            o.pageStep = 50;
            o.sliderPosition = 100;
            const QRect thumb =
                m_style->subControlRect(QStyle::CC_ScrollBar, &o, QStyle::SC_ScrollBarSlider, &s);
            QVERIFY(s.rect().contains(thumb)); // never longer than the bar
            QVERIFY(!s.grab().isNull());
        }
    }

    // With [Selection] Boundary off, the selected tab is the container fill right up to its outer
    // edge, with no accent line; the boundary, when on, is what draws one.
    void selectedTabIsMarkedByFillOnly()
    {
        const auto look = [&](const char *ini, int dy) {
            const auto style = styleFrom(ini);
            QTabBar bar;
            bar.addTab("one");
            bar.addTab("two");
            bar.setCurrentIndex(0);
            bar.setStyle(style.get());
            bar.setPalette(style->theme().palette());
            bar.ensurePolished();
            bar.resize(bar.sizeHint());
            const QImage img = bar.grab().toImage();
            const QRect sel = bar.tabRect(0);
            const QRect other = bar.tabRect(1);
            return std::make_pair(img.pixelColor(sel.center().x(), sel.top() + dy).rgb(),
                                  img.pixelColor(other.center().x(), other.top()).rgb());
        };
        const auto style = styleFrom("[Selection]\nBoundary=false\n");
        const Theme &t = style->theme();
        QCOMPARE(look("[Selection]\nBoundary=false\n", 0).first, t.container().rgb());
        QCOMPARE(look("[Selection]\nBoundary=false\n", 1).first, t.container().rgb());
        // A tab that is not selected has none.
        QCOMPARE(look("[Selection]\nBoundary=false\n", 0).second,
                 t.palette().color(QPalette::Window).rgb());
        // With the boundary on, the top edge of the selected tab is the primary line.
        QCOMPARE(look("[Selection]\nBoundary=true\n", 0).first, t.primary().rgb());
    }

    // [Selection] Boundary: a selected (checked) control's boundary is the primary colour, else its
    // own; a producer's selectBorder slot and keyboard focus win; pressed and disabled keep theirs.
    void selectionBoundaryDrawsThePrimaryEdge()
    {
        const QStyle::State on = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_On;
        const auto edge = [&](const RiceStyle &st, QStyle::State s) {
            return buttonPanel(st, s).pixelColor(0, 12).rgb();
        };
        const auto yes = styleFrom("");
        QCOMPARE(edge(*yes, on), yes->theme().primary().rgb());
        QVERIFY(edge(*yes, on) != yes->theme().border().rgb());
        const auto no = styleFrom("[Selection]\nBoundary=false\n");
        QCOMPARE(edge(*no, on), no->theme().border().rgb());
        // Not selected: the same for both.
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        QCOMPARE(edge(*yes, en), yes->theme().border().rgb());
        // A producer slot beats the boundary.
        const auto slot = styleFrom("[Control.outline]\nselectBorder=muted\n");
        QCOMPARE(edge(*slot, on), slot->theme().muted().rgb());
        // A solid control is already the primary; keyboard focus keeps its ring.
        const auto solid = styleFrom("[Emphasis]\nButton=solid\n[Selection]\nBoundary=false\n");
        QCOMPARE(edge(*solid, on), solid->theme().primary().rgb());
        QCOMPARE(edge(*yes, on | kbFocus), yes->theme().focus().rgb());
        // Disabled keeps its own boundary.
        QCOMPARE(edge(*yes, QStyle::State_Active | QStyle::State_On),
                 yes->theme().disabledBorder().rgb());
    }
    // The dropdown part of a split tool button is a strip as tall as the button: its arrow keeps
    // the size of a menu entry's arrow in the middle of the strip, not stretched to it.
    void splitButtonArrowKeepsItsSize()
    {
        QToolButton btn;
        const QSize strip(16, 28);
        const QImage img = paintOpt(
            [&](QPainter *p, const QStyleOption &o) {
                m_style->drawPrimitive(QStyle::PE_IndicatorArrowDown, &o, p, &btn);
            },
            QStyle::State_Enabled | QStyle::State_Active,
            strip);
        const QRgb window = m_style->theme().palette().color(QPalette::Window).rgb();
        QRect ink;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x)
                if (img.pixelColor(x, y).rgb() != window)
                    ink = ink.united(QRect(x, y, 1, 1));
        QVERIFY(!ink.isEmpty());
        const int side = qMin(strip.width(), m_style->theme().rules().shape.indicatorSize / 2);
        QVERIFY(ink.width() <= side);
        QVERIFY(ink.height() <= side);
        QVERIFY(qAbs(ink.center().x() - strip.width() / 2) <= 1);
        QVERIFY(qAbs(ink.center().y() - strip.height() / 2) <= 1);
    }
    // The tip label is a square window behind a rounded box: the style masks it to the design's
    // corners, and offers no mask when the corners are sharp.
    void toolTipIsMaskedToItsCorners()
    {
        const auto mask = [&](const char *ini, QRegion *region) {
            const auto style = styleFrom(ini);
            QStyleOption o;
            o.rect = QRect(0, 0, 80, 30);
            QStyleHintReturnMask ret;
            const int on = style->styleHint(QStyle::SH_ToolTip_Mask, &o, nullptr, &ret);
            *region = ret.region;
            return on;
        };
        QRegion r;
        QVERIFY(mask("[Shape]\nRadius=10\n", &r));
        QVERIFY(!r.contains(QPoint(0, 0)));
        QVERIFY(!r.contains(QPoint(79, 29)));
        QVERIFY(r.contains(QPoint(40, 15)));
        QVERIFY(r.contains(QPoint(40, 0)));
        QVERIFY(!mask("[Shape]\nRadius=0\n", &r));
    }

    void calendarWeekendsFollowTheTheme()
    {
        // Qt's model colours Saturday and Sunday a fixed red; the style hands them the accent.
        const auto style = styleFrom("[Palette]\naccent=#2a9d8f\n");
        QCalendarWidget cal;
        cal.setStyle(style.get());
        cal.ensurePolished();
        const QColor accent = style->theme().accent();
        QVERIFY(accent != QColor(Qt::red));
        QCOMPARE(cal.weekdayTextFormat(Qt::Saturday).foreground().color(), accent);
        QCOMPARE(cal.weekdayTextFormat(Qt::Sunday).foreground().color(), accent);
        QVERIFY(cal.weekdayTextFormat(Qt::Monday).foreground().style() == Qt::NoBrush);
        cal.setStyle(nullptr);
        QCOMPARE(cal.weekdayTextFormat(Qt::Saturday).foreground().color(), QColor(Qt::red));
    }

    void calendarKeepsAWeekendColourTheApplicationChose()
    {
        const auto style = styleFrom("");
        QCalendarWidget cal;
        QTextCharFormat mine;
        mine.setForeground(QColor(1, 2, 3));
        cal.setWeekdayTextFormat(Qt::Sunday, mine);
        cal.setStyle(style.get());
        cal.ensurePolished();
        QCOMPARE(cal.weekdayTextFormat(Qt::Sunday).foreground().color(), QColor(1, 2, 3));
        QCOMPARE(cal.weekdayTextFormat(Qt::Saturday).foreground().color(), style->theme().accent());
    }

    void progressBarStaysABarWhenStretched()
    {
        QProgressBar b;
        b.setTextVisible(false);
        b.setValue(50);
        b.resize(120, 40);
        const QImage img = shot(&b, "progress-thin");
        const Theme &t = m_style->theme();
        QCOMPARE(img.pixelColor(10, 20).rgb(), t.primary().rgb());
        QCOMPARE(img.pixelColor(10, 2).rgb(), t.palette().color(QPalette::Window).rgb());
        QCOMPARE(img.pixelColor(10, 37).rgb(), t.palette().color(QPalette::Window).rgb());
    }

    void spinBoxArrowsSitBehindASeam()
    {
        QSpinBox sp;
        sp.resize(100, m_rules.shape.controlHeight);
        const QImage img = shot(&sp, "spin");
        QStyleOptionSpinBox o;
        o.initFrom(&sp);
        o.rect = sp.rect();
        o.frame = true;
        o.buttonSymbols = QAbstractSpinBox::UpDownArrows;
        const QRect up = m_style->subControlRect(QStyle::CC_SpinBox, &o, QStyle::SC_SpinBoxUp, &sp);
        const QRect edit =
            m_style->subControlRect(QStyle::CC_SpinBox, &o, QStyle::SC_SpinBoxEditField, &sp);
        QVERIFY(up.left() >= edit.right());
        QCOMPARE(img.pixelColor(up.left(), sp.height() / 2).rgb(), m_style->theme().border().rgb());
    }

    // Paints one primitive or control of the style into a small image, in the given state.
    QImage paintOpt(const std::function<void(QPainter *, const QStyleOption &)> &draw,
                    QStyle::State state,
                    const QSize &size = QSize(60, 24))
    {
        QImage img(size, QImage::Format_ARGB32);
        img.fill(m_style->theme().palette().color(QPalette::Window));
        QStyleOption opt;
        opt.rect = QRect(QPoint(0, 0), size);
        opt.state = state;
        opt.palette = m_style->theme().palette();
        QPainter p(&img);
        draw(&p, opt);
        return img;
    }
    static QRgb centre(const QImage &i)
    {
        return i.pixelColor(i.width() / 2, i.height() / 2).rgb();
    }

    // The shell's state policy for an outline control: disabled > pressed > selected > focus >
    // hover. The fills are tonal (the container, deepened when pressed), the focus is its own
    // wash and beats hover, and a disabled boundary is dimmed rather than dropped.
    void buttonStatesFollowTheShellPolicy()
    {
        const Theme &t = m_style->theme();
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const QColor rest = t.palette().color(QPalette::Button);
        const auto panel = [&](QStyle::State s) {
            return paintOpt(
                [&](QPainter *p, const QStyleOption &o) {
                    m_style->drawPrimitive(QStyle::PE_PanelButtonCommand, &o, p, nullptr);
                },
                s);
        };
        QCOMPARE(centre(panel(en)), rest.rgb());
        QCOMPARE(centre(panel(en | QStyle::State_MouseOver)), t.hover(rest).rgb());
        QCOMPARE(centre(panel(en | QStyle::State_Sunken)), t.pressedContainer().rgb());
        QCOMPARE(centre(panel(en | kbFocus)), t.focusWash(rest).rgb());
        QCOMPARE(centre(panel(en | kbFocus | QStyle::State_MouseOver)), t.focusWash(rest).rgb());
        QCOMPARE(centre(panel(en | QStyle::State_On)), t.container().rgb());
        QCOMPARE(centre(panel(en | QStyle::State_On | QStyle::State_MouseOver)),
                 t.hover(t.container()).rgb());
        const QImage dis = panel(QStyle::State_Active);
        QCOMPARE(dis.pixelColor(0, 12).rgb(), t.disabledBorder().rgb());
        QVERIFY(dis.pixelColor(0, 12).rgb() != t.border().rgb());
        QCOMPARE(panel(en).pixelColor(0, 12).rgb(), t.border().rgb());
        QCOMPARE(panel(en | kbFocus).pixelColor(0, 12).rgb(), t.focus().rgb());
    }
    // [Focus] Visible: after a pointer click a button shows no focus; Visible=always shows it.
    // A text input shows its focus on any focus.
    void focusVisibleFollowsTheKnob()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const Theme &t = m_style->theme();
        const QColor rest = t.palette().color(QPalette::Button);
        const auto panel = [&](RiceStyle *st, QStyle::State s) {
            return paintOpt(
                [&](QPainter *p, const QStyleOption &o) {
                    st->drawPrimitive(QStyle::PE_PanelButtonCommand, &o, p, nullptr);
                },
                s);
        };
        const QImage pointer = panel(m_style, en | QStyle::State_HasFocus);
        QCOMPARE(centre(pointer), rest.rgb());
        QCOMPARE(pointer.pixelColor(0, 12).rgb(), t.border().rgb());
        Rules always = m_rules;
        always.focus.always = true;
        RiceStyle seen(always);
        const QImage shown = panel(&seen, en | QStyle::State_HasFocus);
        QCOMPARE(centre(shown), seen.theme().focusWash(rest).rgb());
        QCOMPARE(shown.pixelColor(0, 12).rgb(), seen.theme().focus().rgb());

        QLineEdit edit;
        edit.setStyle(m_style);
        edit.setPalette(t.palette());
        edit.show();
        edit.activateWindow();
        QVERIFY(QTest::qWaitForWindowActive(&edit));
        edit.setFocus(Qt::MouseFocusReason);
        QCOMPARE(edit.grab().toImage().pixelColor(0, edit.height() / 2).rgb(), t.focus().rgb());
    }
    // [Focus] Mode places the ring: inset inside the border box, border over the border and
    // past it, outer clear of the box by FocusOffset.
    void focusRingFollowsTheMode()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto ringAt = [&](Rules::Focus::Mode mode, int x) {
            Rules r = m_rules;
            r.focus.mode = mode;
            r.shape.focusWidth = 2;
            r.shape.focusOffset = 3;
            r.shape.borderWidth = 1;
            RiceStyle st(r);
            QImage img(QSize(40, 40), QImage::Format_ARGB32);
            img.fill(Qt::black);
            QStyleOptionFocusRect o;
            o.rect = QRect(10, 10, 20, 20);
            o.state = en | kbFocus;
            o.palette = st.theme().palette();
            QPainter p(&img);
            st.drawPrimitive(QStyle::PE_FrameFocusRect, &o, &p, nullptr);
            p.end();
            return img.pixelColor(x, 20).rgb() == st.theme().focus().rgb();
        };
        using Mode = Rules::Focus::Mode;
        // Inset: the ring takes the two pixels inside the rect's left edge (x 10, 11).
        QVERIFY(ringAt(Mode::Inset, 10) && ringAt(Mode::Inset, 11));
        QVERIFY(!ringAt(Mode::Inset, 9) && !ringAt(Mode::Inset, 12));
        // Border: grows by FocusWidth - BorderWidth = 1 (x 9, 10).
        QVERIFY(ringAt(Mode::Border, 9) && ringAt(Mode::Border, 10));
        QVERIFY(!ringAt(Mode::Border, 8) && !ringAt(Mode::Border, 11));
        // Outer: grows by FocusOffset + FocusWidth = 5 (x 5, 6).
        QVERIFY(ringAt(Mode::Outer, 5) && ringAt(Mode::Outer, 6));
        QVERIFY(!ringAt(Mode::Outer, 4) && !ringAt(Mode::Outer, 7));
    }
    // A style from an inline config, over the defaults.
    static std::unique_ptr<RiceStyle> styleFrom(const char *ini)
    {
        return std::make_unique<RiceStyle>(Rules::fromIni(Ini::parse(QString::fromUtf8(ini))));
    }
    QImage buttonPanel(const RiceStyle &st, QStyle::State state)
    {
        return paintOpt(
            [&](QPainter *p, const QStyleOption &o) {
                st.drawPrimitive(QStyle::PE_PanelButtonCommand, &o, p, nullptr);
            },
            state);
    }
    // The hook index maps a QStyle enumerator to its manifest element, and only those.
    void hookIndexNamesTheElement()
    {
        const ElementDef *d = elementForHook(HookKind::Primitive, QStyle::PE_PanelButtonCommand);
        QVERIFY(d);
        QCOMPARE(QString::fromLatin1(d->id), QStringLiteral("push-button"));
        const ElementDef *c = elementForHook(HookKind::Contents, QStyle::CT_PushButton);
        QVERIFY(c);
        QCOMPARE(QString::fromLatin1(c->id), QStringLiteral("push-button"));
        QVERIFY(!elementForHook(HookKind::Primitive, QStyle::PE_CustomBase));
        // The same number in another kind is another enumerator.
        QVERIFY(elementForHook(HookKind::Control, QStyle::CE_PushButton));
    }
    // [Element.<id>] replaces the resting look through the central dispatch; states still win.
    void elementOverrideReplacesTheRestingLook()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Element.push-button]\nFill=#336699\nBorder=#ffcc00\n"
                                  "BorderWidth=3\nRadius=0\n");
        const QImage rest = buttonPanel(*st, en);
        QCOMPARE(centre(rest), QColor("#336699").rgb());
        QCOMPARE(rest.pixelColor(2, 12).rgb(), QColor("#ffcc00").rgb());
        QVERIFY(rest.pixelColor(3, 12).rgb() != QColor("#ffcc00").rgb()); // 3 px wide
        QVERIFY(centre(buttonPanel(*st, en | QStyle::State_MouseOver)) != centre(rest));
        QCOMPARE(centre(buttonPanel(*st, QStyle::State_Active)), st->theme().disabledFill().rgb());
        // Another element is untouched.
        QCOMPARE(centre(buttonPanel(*styleFrom(""), en)),
                 styleFrom("")->theme().palette().color(QPalette::Button).rgb());
    }
    // [Emphasis] moves a family's resting look; an element's own Emphasis beats the family's.
    void emphasisMovesTheRestingLook()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const QRgb window = styleFrom("")->theme().palette().color(QPalette::Window).rgb();
        const auto solid = styleFrom("[Emphasis]\nButton=solid\n");
        QCOMPARE(centre(buttonPanel(*solid, en)), solid->theme().primary().rgb());
        QCOMPARE(centre(buttonPanel(*solid, en | QStyle::State_MouseOver)),
                 solid->theme().hover(solid->theme().primary()).rgb());
        QCOMPARE(centre(buttonPanel(*solid, en | QStyle::State_Sunken)),
                 solid->theme().pressed(solid->theme().primary()).rgb());
        const auto flat = styleFrom("[Emphasis]\nButton=flat\n");
        QCOMPARE(centre(buttonPanel(*flat, en)), window);
        QCOMPARE(buttonPanel(*flat, en).pixelColor(0, 12).rgb(), window);
        const auto both =
            styleFrom("[Emphasis]\nButton=solid\n[Element.push-button]\nEmphasis=flat\n");
        QCOMPARE(centre(buttonPanel(*both, en)), window);
    }
    // PaddingX/PaddingY replace the engine's padding on an axis; MinHeight is a floor.
    void elementSizesFollowTheOverride()
    {
        const auto plain = styleFrom("");
        QStyleOptionButton o;
        const QSize content(50, 10);
        const QSize base = plain->sizeFromContents(QStyle::CT_PushButton, &o, content, nullptr);
        const int pad = plain->theme().rules().shape.padding;
        const auto wide = styleFrom("[Element.push-button]\nPaddingX=20\n");
        QCOMPARE(wide->sizeFromContents(QStyle::CT_PushButton, &o, content, nullptr).width(),
                 base.width() + 2 * (20 - pad));
        QCOMPARE(wide->sizeFromContents(QStyle::CT_PushButton, &o, content, nullptr).height(),
                 base.height());
        const auto tall = styleFrom("[Element.push-button]\nMinHeight=90\n");
        QCOMPARE(tall->sizeFromContents(QStyle::CT_PushButton, &o, content, nullptr).height(), 90);
        const auto small = styleFrom("[Element.push-button]\nMinHeight=4\n");
        QCOMPARE(small->sizeFromContents(QStyle::CT_PushButton, &o, content, nullptr).height(),
                 base.height());
    }
    // An override is held to the contrast floors like the palette: a Text below the floor on its
    // Fill is replaced, a Border below the boundary floor is raised; Enforce=false only reports.
    void elementOverrideIsContrastGuarded()
    {
        const auto st = styleFrom("[Element.push-button]\nFill=#101010\nText=#181818\n"
                                  "Border=#121212\n");
        const Theme::Element *e = st->theme().element(QStringLiteral("push-button"));
        QVERIFY(e);
        QVERIFY(st->theme().contrast(e->text, e->fill) >= 4.5);
        QVERIFY(st->theme().contrast(e->border, st->theme().palette().color(QPalette::Window)) >=
                3.0);
        QVERIFY(st->theme().corrections().filter("[Element.push-button] Text replaced").size() ==
                1);
        QVERIFY(st->theme().corrections().filter("[Element.push-button] Border raised").size() ==
                1);
        const auto off = styleFrom("[Contrast]\nEnforce=false\n[Element.push-button]\n"
                                   "Fill=#101010\nText=#181818\n");
        QCOMPARE(off->theme().element(QStringLiteral("push-button"))->text.rgb(),
                 QColor("#181818").rgb());
        QVERIFY(off->theme().corrections().filter("[Element.push-button] Text fails").size() == 1);
    }
    // A label takes the element's Text at rest.
    void elementTextColoursTheLabel()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Element.push-button]\nText=#ff0000\n");
        QFont big;
        big.setPixelSize(40);
        big.setBold(true);
        const auto red = [&](const RiceStyle &s) {
            QImage img(QSize(120, 60), QImage::Format_ARGB32);
            img.fill(s.theme().palette().color(QPalette::Window));
            QStyleOptionButton o;
            o.rect = img.rect();
            o.state = en;
            o.text = QStringLiteral("WW");
            o.palette = s.theme().palette();
            o.fontMetrics = QFontMetrics(big);
            QPainter p(&img);
            p.setFont(big);
            s.drawControl(QStyle::CE_PushButtonLabel, &o, &p, nullptr);
            p.end();
            int n = 0;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    n += img.pixelColor(x, y).rgb() == QColor(Qt::red).rgb();
            return n;
        };
        QVERIFY(red(*st) > 50);
        QCOMPARE(red(*styleFrom("")), 0);
    }
    // What the producer's [Control.<emphasis>] names for each state is what the button paints, over
    // the engine's own look for a slot it leaves unset.
    void buttonSlotsFollowTheProfile()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.outline]\nrestBorder=focus\nhoverBorder=primary\n"
                                  "pressedFill=primary\npressedBorder=text\n"
                                  "selectFill=primaryHover\nselectBorder=muted\n"
                                  "disabledFill=primaryPressed\ndisabledBorder=outline\n");
        const Theme &t = st->theme();
        const auto edge = [&](QStyle::State s) {
            return buttonPanel(*st, s).pixelColor(0, 12).rgb();
        };
        QCOMPARE(edge(en), t.focus().rgb());
        QCOMPARE(edge(en | QStyle::State_MouseOver), t.primary().rgb());
        QCOMPARE(centre(buttonPanel(*st, en | QStyle::State_Sunken)), t.primary().rgb());
        QCOMPARE(edge(en | QStyle::State_Sunken), t.rules().colors.text.rgb());
        QCOMPARE(centre(buttonPanel(*st, en | QStyle::State_On)), t.hover(t.primary()).rgb());
        QCOMPARE(edge(en | QStyle::State_On), t.muted().rgb());
        QCOMPARE(centre(buttonPanel(*st, QStyle::State_Active)), t.pressed(t.primary()).rgb());
        QCOMPARE(edge(QStyle::State_Active), t.border().rgb());
        // A slot not named keeps the engine's own look (here: the unprofiled style's).
        const auto own = styleFrom("");
        QCOMPARE(centre(buttonPanel(*st, en)), centre(buttonPanel(*own, en)));
        // Another emphasis is not touched: a flat button rests without a border, whatever the
        // outline table says.
        const auto flat =
            styleFrom("[Control.outline]\nrestBorder=focus\n[Emphasis]\nButton=flat\n");
        QCOMPARE(buttonPanel(*flat, en).pixelColor(0, 12).rgb(),
                 flat->theme().palette().color(QPalette::Window).rgb());
        // The emphasis picks the table: a solid button reads [Control.solid].
        const auto solid =
            styleFrom("[Control.solid]\nhoverBorder=text\n[Emphasis]\nButton=solid\n");
        const QRgb text = solid->theme().rules().colors.text.rgb();
        QCOMPARE(buttonPanel(*solid, en | QStyle::State_MouseOver).pixelColor(0, 12).rgb(), text);
        QVERIFY(buttonPanel(*solid, en).pixelColor(0, 12).rgb() != text);
        // PointerHover=false: a hover border is the resting one.
        const auto deaf = styleFrom("[State]\nPointerHover=false\n[Control.outline]\n"
                                    "hoverBorder=primary\nrestBorder=focus\n");
        QCOMPARE(buttonPanel(*deaf, en | QStyle::State_MouseOver).pixelColor(0, 12).rgb(),
                 deaf->theme().focus().rgb());
        // An element's own Border still wins at rest.
        const auto el = styleFrom("[Control.outline]\nrestBorder=focus\n"
                                  "[Element.push-button]\nBorder=#ffcc00\n");
        QCOMPARE(buttonPanel(*el, en).pixelColor(0, 12).rgb(), QColor("#ffcc00").rgb());
    }
    // Keyboard focus keeps its own boundary colour over a hover or selected slot. The slots name
    // roles other than the focus colour, so each is seen without focus and beaten with it.
    void focusBeatsTheBorderSlots()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.outline]\nhoverBorder=text\nselectBorder=muted\n");
        const Theme &t = st->theme();
        const QRgb focus = t.focus().rgb();
        const auto edge = [&](QStyle::State s) {
            return buttonPanel(*st, s).pixelColor(0, 12).rgb();
        };
        QCOMPARE(edge(en | QStyle::State_MouseOver), t.rules().colors.text.rgb());
        QCOMPARE(edge(en | QStyle::State_On), t.muted().rgb());
        QCOMPARE(edge(en | kbFocus | QStyle::State_MouseOver), focus);
        QCOMPARE(edge(en | kbFocus | QStyle::State_On), focus);
    }
    // An input rests on the base; its hover border and disabled fill come from the profile.
    void inputSlotsFollowTheProfile()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.outline]\nhoverBorder=primary\nrestBorder=muted\n"
                                  "disabledFill=primaryText\n");
        const auto field = [&](QStyle::State s) {
            return paintOpt(
                [&](QPainter *p, const QStyleOption &o) {
                    st->drawPrimitive(QStyle::PE_FrameLineEdit, &o, p, nullptr);
                },
                s);
        };
        QCOMPARE(field(en).pixelColor(0, 12).rgb(), st->theme().muted().rgb());
        QCOMPARE(field(en | QStyle::State_MouseOver).pixelColor(0, 12).rgb(),
                 st->theme().primary().rgb());
        QCOMPARE(centre(field(QStyle::State_Active)), st->theme().primaryText().rgb());
    }
    // A selected tab, row and menu item take the flat table: SelectFill and SelectText. The text
    // role (muted) is none the engine paints for a selected item itself, so a path that drops the
    // slot cannot pass by coincidence; the unprofiled style is the control for each.
    void selectionSlotsFollowTheProfile()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.flat]\nselectFill=primary\nselectText=muted\n");
        const auto own = styleFrom("");
        const Theme &t = st->theme();
        QFont big;
        big.setPixelSize(40);
        big.setBold(true);
        const auto count = [](const QImage &img, const QColor &c) {
            int n = 0;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    n += img.pixelColor(x, y).rgb() == c.rgb();
            return n;
        };
        const QColor ink = t.muted();
        const auto tab = [&](const RiceStyle &s) {
            QStyleOptionTab o;
            o.rect = QRect(0, 0, 120, 60);
            o.state = en | QStyle::State_Selected;
            o.palette = t.palette();
            o.shape = QTabBar::RoundedNorth;
            o.text = QStringLiteral("WW");
            o.fontMetrics = QFontMetrics(big);
            QImage img(o.rect.size(), QImage::Format_ARGB32);
            img.fill(t.palette().color(QPalette::Window));
            QPainter p(&img);
            s.drawControl(QStyle::CE_TabBarTabShape, &o, &p, nullptr);
            p.setFont(big);
            s.drawControl(QStyle::CE_TabBarTabLabel, &o, &p, nullptr);
            return img;
        };
        const auto row = [&](const RiceStyle &s) {
            QStyleOptionViewItem o;
            o.rect = QRect(0, 0, 120, 60);
            o.state = en | QStyle::State_Selected;
            o.palette = t.palette();
            o.features = QStyleOptionViewItem::HasDisplay;
            o.text = QStringLiteral("WW");
            o.font = big;
            o.fontMetrics = QFontMetrics(big);
            o.displayAlignment = Qt::AlignCenter;
            QImage img(o.rect.size(), QImage::Format_ARGB32);
            img.fill(t.palette().color(QPalette::Base));
            QPainter p(&img);
            s.drawPrimitive(QStyle::PE_PanelItemViewItem, &o, &p, nullptr);
            s.drawControl(QStyle::CE_ItemViewItem, &o, &p, nullptr);
            return img;
        };
        const auto menu = [&](const RiceStyle &s) {
            QStyleOptionMenuItem o;
            o.rect = QRect(0, 0, 160, 60);
            o.palette = t.palette();
            o.menuItemType = QStyleOptionMenuItem::Normal;
            o.text = QStringLiteral("WW");
            o.font = big;
            o.fontMetrics = QFontMetrics(big);
            o.state = en | QStyle::State_Selected;
            QImage img(o.rect.size(), QImage::Format_ARGB32);
            img.fill(t.palette().color(QPalette::Window));
            QPainter p(&img);
            p.setFont(big);
            s.drawControl(QStyle::CE_MenuItem, &o, &p, nullptr);
            return img;
        };
        const QImage ti = tab(*st), ri = row(*st), mi = menu(*st);
        QCOMPARE(ti.pixelColor(60, 30).rgb(), t.primary().rgb());
        QCOMPARE(ri.pixelColor(2, 2).rgb(), t.primary().rgb());
        QCOMPARE(mi.pixelColor(mi.width() - 8, 30).rgb(), t.primary().rgb());
        QVERIFY(count(ti, ink) > 50);
        QVERIFY(count(ri, ink) > 50);
        QVERIFY(count(mi, ink) > 50);
        // Without the profile none of it is painted.
        const QImage to = tab(*own), ro = row(*own), mo = menu(*own);
        QVERIFY(to.pixelColor(60, 30).rgb() != t.primary().rgb());
        QVERIFY(ro.pixelColor(2, 2).rgb() != t.primary().rgb());
        QVERIFY(mo.pixelColor(mo.width() - 8, 30).rgb() != t.primary().rgb());
        QCOMPARE(count(to, ink), 0);
        QCOMPARE(count(ro, ink), 0);
        QCOMPARE(count(mo, ink), 0);
    }
    // The menu-bar entry and the tool button take the producer's slots, as the rest do.
    void barAndToolSlotsFollowTheProfile()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.flat]\nselectFill=primary\nselectText=muted\n"
                                  "hoverBorder=primary\n");
        const auto own = styleFrom("");
        const Theme &t = st->theme();
        QFont big;
        big.setPixelSize(40);
        big.setBold(true);
        const auto count = [](const QImage &img, const QColor &c) {
            int n = 0;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    n += img.pixelColor(x, y).rgb() == c.rgb();
            return n;
        };
        const auto bar = [&](const RiceStyle &s, QStyle::State state) {
            QStyleOptionMenuItem o;
            o.rect = QRect(0, 0, 120, 60);
            o.palette = t.palette();
            o.menuItemType = QStyleOptionMenuItem::Normal;
            o.text = QStringLiteral("WW");
            o.font = big;
            o.fontMetrics = QFontMetrics(big);
            o.state = en | state;
            QImage img(o.rect.size(), QImage::Format_ARGB32);
            img.fill(t.palette().color(QPalette::Window));
            QPainter p(&img);
            p.setFont(big);
            s.drawControl(QStyle::CE_MenuBarItem, &o, &p, nullptr);
            return img;
        };
        const auto tool = [&](const RiceStyle &s, QStyle::State state) {
            QStyleOptionToolButton o;
            o.rect = QRect(0, 0, 120, 60);
            o.state = en | state;
            o.palette = t.palette();
            QImage img(o.rect.size(), QImage::Format_ARGB32);
            img.fill(t.palette().color(QPalette::Window));
            QPainter p(&img);
            s.drawPrimitive(QStyle::PE_PanelButtonTool, &o, &p, nullptr);
            return img;
        };
        // An open entry is the selected control: select fill and text.
        const QImage open = bar(*st, QStyle::State_Sunken);
        QCOMPARE(open.pixelColor(60, 2).rgb(), t.primary().rgb());
        QVERIFY(count(open, t.muted()) > 50);
        QVERIFY(bar(*own, QStyle::State_Sunken).pixelColor(60, 2).rgb() != t.primary().rgb());
        QCOMPARE(count(bar(*own, QStyle::State_Sunken), t.muted()), 0);
        // A reached entry gets the hover border.
        QCOMPARE(bar(*st, QStyle::State_Selected).pixelColor(60, 0).rgb(), t.primary().rgb());
        QVERIFY(bar(*own, QStyle::State_Selected).pixelColor(60, 0).rgb() != t.primary().rgb());
        // A checked tool button is the selected control; a hovered one gets the hover border.
        QCOMPARE(tool(*st, QStyle::State_On).pixelColor(60, 30).rgb(), t.primary().rgb());
        QVERIFY(tool(*own, QStyle::State_On).pixelColor(60, 30).rgb() != t.primary().rgb());
        QCOMPARE(tool(*st, QStyle::State_MouseOver).pixelColor(60, 0).rgb(), t.primary().rgb());
        QVERIFY(tool(*own, QStyle::State_MouseOver).pixelColor(60, 0).rgb() != t.primary().rgb());
        // Untouched, it stays flat: the window shows through.
        QCOMPARE(tool(*st, QStyle::State_None).pixelColor(60, 0).rgb(),
                 t.palette().color(QPalette::Window).rgb());
    }
    // The check and radio indicators and the header section take the producer's slots too.
    void indicatorAndHeaderSlotsFollowTheProfile()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.outline]\nrestBorder=primary\nhoverBorder=muted\n"
                                  "pressedFill=primary\n[Control.flat]\npressedFill=primary\n");
        const auto own = styleFrom("");
        const Theme &t = st->theme();
        const auto indicator =
            [&](const RiceStyle &s, QStyle::PrimitiveElement pe, QStyle::State state) {
                QStyleOptionButton o;
                o.rect = QRect(0, 0, 40, 40);
                o.state = en | state;
                o.palette = t.palette();
                QImage img(o.rect.size(), QImage::Format_ARGB32);
                img.fill(t.palette().color(QPalette::Window));
                QPainter p(&img);
                s.drawPrimitive(pe, &o, &p, nullptr);
                return img;
            };
        const auto count = [](const QImage &img, const QColor &c) {
            int n = 0;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    n += qAbs(img.pixelColor(x, y).red() - c.red()) < 12 &&
                         qAbs(img.pixelColor(x, y).green() - c.green()) < 12 &&
                         qAbs(img.pixelColor(x, y).blue() - c.blue()) <
                             12; // a round edge is anti-aliased
            return n;
        };
        for (const auto pe : {QStyle::PE_IndicatorCheckBox, QStyle::PE_IndicatorRadioButton}) {
            // Unchecked: the resting boundary is the slot's, and hovering takes the hover slot.
            QVERIFY(count(indicator(*st, pe, QStyle::State_Off), t.primary()) > 4);
            QCOMPARE(count(indicator(*own, pe, QStyle::State_Off), t.primary()), 0);
            QVERIFY(count(indicator(*st, pe, QStyle::State_Off | QStyle::State_MouseOver),
                          t.muted()) > 4);
            QCOMPARE(
                count(indicator(*own, pe, QStyle::State_Off | QStyle::State_MouseOver), t.muted()),
                0);
        }
        // A checked box keeps its own primary fill whatever the slots say.
        QCOMPARE(
            indicator(*st, QStyle::PE_IndicatorCheckBox, QStyle::State_On).pixelColor(3, 20).rgb(),
            t.primary().rgb());
        // A pressed header section takes the pressed fill.
        const auto header = [&](const RiceStyle &s) {
            QStyleOptionHeader o;
            o.rect = QRect(0, 0, 60, 30);
            o.state = en | QStyle::State_Sunken;
            o.palette = t.palette();
            QImage img(o.rect.size(), QImage::Format_ARGB32);
            img.fill(Qt::transparent);
            QPainter p(&img);
            s.drawControl(QStyle::CE_HeaderSection, &o, &p, nullptr);
            return img;
        };
        QCOMPARE(header(*st).pixelColor(30, 5).rgb(), t.primary().rgb());
        QVERIFY(header(*own).pixelColor(30, 5).rgb() != t.primary().rgb());
    }
    // A checked button's label takes SelectText; a pressed one keeps the container's text.
    void checkedLabelTakesSelectText()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto st = styleFrom("[Control.outline]\nselectText=focus\n");
        QFont big;
        big.setPixelSize(40);
        big.setBold(true);
        const auto count = [&](QStyle::State s, const QColor &c) {
            QImage img(QSize(120, 60), QImage::Format_ARGB32);
            img.fill(Qt::transparent);
            QStyleOptionButton o;
            o.rect = img.rect();
            o.state = s;
            o.text = QStringLiteral("WW");
            o.palette = st->theme().palette();
            o.fontMetrics = QFontMetrics(big);
            QPainter p(&img);
            p.setFont(big);
            st->drawControl(QStyle::CE_PushButtonLabel, &o, &p, nullptr);
            p.end();
            int n = 0;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    n += img.pixelColor(x, y).rgb() == c.rgb();
            return n;
        };
        QVERIFY(count(en | QStyle::State_On, st->theme().focus()) > 50);
        QCOMPARE(count(en, st->theme().focus()), 0);
        QCOMPARE(count(en | QStyle::State_On | QStyle::State_Sunken, st->theme().focus()), 0);
    }
    // A flat tool button shows keyboard focus even though it is otherwise invisible at rest.
    void toolButtonShowsFocus()
    {
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        const auto tool = [&](QStyle::State s) {
            return paintOpt(
                [&](QPainter *p, const QStyleOption &o) {
                    m_style->drawPrimitive(QStyle::PE_PanelButtonTool, &o, p, nullptr);
                },
                s);
        };
        const QRgb window = m_style->theme().palette().color(QPalette::Window).rgb();
        QCOMPARE(centre(tool(en)), window);
        QCOMPARE(centre(tool(en | kbFocus)), m_style->theme().focusWash(QColor(window)).rgb());
    }
    // A menu row under the pointer is hovered, not selected: the hover wash, never the container.
    void menuRowUnderPointerIsHoverNotSelection()
    {
        const Theme &t = m_style->theme();
        QStyleOptionMenuItem m;
        m.rect = QRect(0, 0, 120, 28);
        m.palette = t.palette();
        m.menuItemType = QStyleOptionMenuItem::Normal;
        m.text = "Item";
        m.state = QStyle::State_Enabled | QStyle::State_Active | QStyle::State_Selected;
        QImage img(m.rect.size(), QImage::Format_ARGB32);
        // The popup is filled with the elevated colour, which the row is washed over.
        const QColor win = t.paintColor(QStringLiteral("@elevated"));
        img.fill(win);
        QPainter p(&img);
        m_style->drawControl(QStyle::CE_MenuItem, &m, &p, nullptr);
        p.end();
        const QRgb got = img.pixelColor(img.width() - 8, img.height() / 2).rgb();
        QCOMPARE(got, t.hover(win).rgb());
        QVERIFY(got != t.container().rgb());
        // The lit row's edge (3 px in from the item) is the selection boundary.
        QCOMPARE(img.pixelColor(img.width() - 4, img.height() / 2).rgb(), t.primary().rgb());
    }
    // A checked or pressed button's label is drawn in the text colour of the fill under it.
    void stateButtonLabelUsesContainerText()
    {
        const Theme &t = m_style->theme();
        const auto labelPixels = [&](QStyle::State s) {
            QStyleOptionButton b;
            b.rect = QRect(0, 0, 80, 28);
            b.palette = t.palette();
            b.text = "WWWW";
            b.state = s;
            QImage img(b.rect.size(), QImage::Format_ARGB32);
            img.fill(Qt::transparent);
            QPainter p(&img);
            m_style->drawControl(QStyle::CE_PushButtonLabel, &b, &p, nullptr);
            p.end();
            QSet<QRgb> seen;
            for (int y = 0; y < img.height(); ++y)
                for (int x = 0; x < img.width(); ++x)
                    if (qAlpha(img.pixel(x, y)) == 255)
                        seen.insert(img.pixel(x, y));
            return seen;
        };
        const QStyle::State en = QStyle::State_Enabled | QStyle::State_Active;
        QVERIFY(labelPixels(en | QStyle::State_On).contains(t.containerText().rgb()));
        QVERIFY(labelPixels(en | QStyle::State_Sunken).contains(t.containerText().rgb()));
        QVERIFY(!labelPixels(en).contains(t.containerText().rgb()) ||
                t.containerText() == t.palette().color(QPalette::ButtonText));
    }

    void menuBarEntryIsFlatUntilActive()
    {
        QMenuBar bar;
        bar.addMenu("File")->addAction("x");
        bar.addMenu("Edit")->addAction("y");
        const QImage img = shot(&bar, "menubar");
        const QRect r0 = bar.actionGeometry(bar.actions().at(0));
        QCOMPARE(img.pixelColor(r0.left() + 1, r0.center().y()).rgb(),
                 m_style->theme().palette().color(QPalette::Window).rgb());
        bar.setActiveAction(bar.actions().at(0));
        const QImage on = bar.grab().toImage().convertToFormat(QImage::Format_ARGB32);
        const QColor got = on.pixelColor(r0.left() + 1, r0.center().y()).toRgb();
        QCOMPARE(got.rgb(), m_style->theme().container().rgb());
    }

    void treeAndHeaderRender()
    {
        QTreeWidget tree;
        tree.setHeaderLabels({"name", "kind"});
        auto *top = new QTreeWidgetItem(&tree, {"folder", "dir"});
        new QTreeWidgetItem(top, {"file", "txt"});
        top->setExpanded(true);
        tree.setSortingEnabled(true);
        tree.sortByColumn(0, Qt::AscendingOrder);
        tree.resize(300, 160);
        QVERIFY(!shot(&tree, "tree").isNull());
    }
};

QTEST_MAIN(TestRender)
#include "test-render.moc"
