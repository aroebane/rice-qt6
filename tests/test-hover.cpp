// SPDX-License-Identifier: GPL-3.0-or-later
// Real widgets under a real pointer: does hover reach the style? The style records the state of
// every option it is asked to draw for the widget under test; a pointer resting on the widget
// must show up as State_MouseOver (or State_Selected on a menu row, which is how QMenu says
// "pointed at"). What a painter then does with the state is test-render's business.
#include <QtTest>
#include <QtWidgets>
#include <memory>

#include "ricestyle.h"

using namespace rice;

namespace
{
class SpyStyle : public RiceStyle
{
  public:
    using RiceStyle::RiceStyle;
    mutable const QWidget *target = nullptr;
    mutable bool over = false;
    mutable bool selected = false;
    // Narrow what counts: one control element, one option rect, one menu text (unset: any).
    mutable int control = -1;
    mutable QRect rect;
    mutable QString text;

    void note(const QStyleOption *o, const QWidget *w, int e = -1) const
    {
        if (!target || !w || !(w == target || target->isAncestorOf(w) || w->isAncestorOf(target)))
            return;
        if (control >= 0 && e != control)
            return;
        if (rect.isValid() && o->rect != rect)
            return;
        if (!text.isEmpty()) {
            const auto *m = qstyleoption_cast<const QStyleOptionMenuItem *>(o);
            if (!m || m->text != text)
                return;
        }
        if (o->state & State_MouseOver)
            over = true;
        if (o->state & State_Selected)
            selected = true;
    }
    void drawPrimitive(PrimitiveElement e,
                       const QStyleOption *o,
                       QPainter *p,
                       const QWidget *w) const override
    {
        note(o, w);
        RiceStyle::drawPrimitive(e, o, p, w);
    }
    void drawControl(ControlElement e,
                     const QStyleOption *o,
                     QPainter *p,
                     const QWidget *w) const override
    {
        note(o, w, e);
        RiceStyle::drawControl(e, o, p, w);
    }
    void drawComplexControl(ComplexControl c,
                            const QStyleOptionComplex *o,
                            QPainter *p,
                            const QWidget *w) const override
    {
        note(o, w);
        RiceStyle::drawComplexControl(c, o, p, w);
    }
};
} // namespace

class TestHover : public QObject
{
    Q_OBJECT
    SpyStyle *m_style = nullptr;

    // Puts `w` (shown, not a window of its own unless `own`) under the pointer at `at` and says
    // whether the style was handed a hovered option for it. The pointer first waits elsewhere
    // in the same window, so the widget is repainted for the move onto it.
    bool hovered(QWidget *w, QPoint at, bool selectedCounts = false, bool native = false)
    {
        QWidget *win = w->window();
        m_style->target = w;
        m_style->over = m_style->selected = false;
        QTest::mouseMove(win, QPoint(2, 2));
        QTest::qWait(30);
        m_style->over = m_style->selected = false;
        const QPoint to = w->mapTo(win, at);
        QTest::mouseMove(win, to);
        QTest::qWait(30);
        if (native) {
            // QTest's events are flagged synthesized, which QMenuBar ignores; a pointer's are not.
            for (int dx : {0, 1}) {
                QMouseEvent ev(QEvent::MouseMove,
                               QPointF(at + QPoint(dx, 0)),
                               QPointF(w->mapToGlobal(at + QPoint(dx, 0))),
                               Qt::NoButton,
                               Qt::NoButton,
                               Qt::NoModifier);
                QCoreApplication::sendEvent(w, &ev);
            }
        } else {
            QTest::mouseMove(win, to + QPoint(1, 0));
        }
        QTest::qWait(30);
        w->repaint();
        w->update();
        QCoreApplication::processEvents();
        m_style->target = nullptr;
        m_style->control = -1;
        m_style->rect = QRect();
        m_style->text.clear();
        return selectedCounts ? m_style->selected : m_style->over;
    }
    // A widget in a window of its own, with room for the pointer to wait.
    struct Frame {
        QWidget host;
        explicit Frame(SpyStyle *s, QWidget *w)
        {
            host.setStyle(s);
            host.resize(500, 400);
            w->setParent(&host);
            w->move(150, 120);
            host.move(40, 40);
            host.show();
            w->show();
            QVERIFY(QTest::qWaitForWindowExposed(&host));
        }
        ~Frame()
        {
            for (QWidget *c : host.findChildren<QWidget *>(Qt::FindDirectChildrenOnly))
                c->setParent(nullptr);
        }
    };
    static void styled(SpyStyle *s, QWidget *w)
    {
        w->setStyle(s);
        w->setPalette(s->theme().palette());
        for (QWidget *c : w->findChildren<QWidget *>())
            c->setStyle(s);
    }

    // The largest per-channel change between two renders of the same option.
    static int delta(const QImage &a, const QImage &b)
    {
        int d = 0;
        for (int y = 0; y < a.height(); ++y)
            for (int x = 0; x < a.width(); ++x) {
                const QColor p = a.pixelColor(x, y), q = b.pixelColor(x, y);
                d = qMax(d,
                         qMax(qAbs(p.red() - q.red()),
                              qMax(qAbs(p.green() - q.green()), qAbs(p.blue() - q.blue()))));
            }
        return d;
    }
    // How much the part shows when the pointer is on it (or, for a menu row, when it is current).
    int shows(const std::function<void(QStyle *, QPainter *, QStyle::State)> &draw,
              QStyle *style = nullptr)
    {
        QStyle *st = style ? style : m_style;
        QImage img[2];
        for (int i = 0; i < 2; ++i) {
            img[i] = QImage(160, 40, QImage::Format_ARGB32);
            img[i].fill(st->standardPalette().color(QPalette::Window));
            QPainter p(&img[i]);
            draw(st,
                 &p,
                 QStyle::State_Enabled | QStyle::State_Active |
                     (i ? QStyle::State_MouseOver : QStyle::State_None));
        }
        return delta(img[0], img[1]);
    }

  private slots:
    void initTestCase()
    {
        const QByteArray cfg = qgetenv("RICE_HOVER_CONFIG"); // a visual check of another look
        m_style = new SpyStyle(cfg.isEmpty() ? Rules::defaults()
                                             : Rules::loadFrom(QString::fromLocal8Bit(cfg)));
    }
    void cleanupTestCase()
    {
        delete m_style;
    }

#define SPY_CASE(NAME, MAKE, SIZE, AT)                                                             \
    void NAME()                                                                                    \
    {                                                                                              \
        MAKE;                                                                                      \
        styled(m_style, &w);                                                                       \
        w.resize SIZE;                                                                             \
        Frame f(m_style, &w);                                                                      \
        QVERIFY(hovered(&w, AT));                                                                  \
    }
    SPY_CASE(pushButton, QPushButton w("Hello"), (120, 32), QPoint(60, 16))
    SPY_CASE(toolButton, QToolButton w; w.setText("Tool"), (80, 32), QPoint(40, 16))
    SPY_CASE(checkBox, QCheckBox w("Check"), (120, 28), QPoint(10, 14))
    SPY_CASE(radioButton, QRadioButton w("Radio"), (120, 28), QPoint(10, 14))
    SPY_CASE(comboBox, QComboBox w; w.addItems({"a", "b"}), (120, 32), QPoint(60, 16))
    SPY_CASE(spinBox, QSpinBox w, (120, 32), QPoint(110, 8))
    SPY_CASE(slider, QSlider w(Qt::Horizontal), (200, 28), QPoint(8, 14))
    SPY_CASE(scrollBar, QScrollBar w(Qt::Vertical); w.setRange(0, 100), (16, 160), QPoint(8, 20))
    SPY_CASE(groupBox, QGroupBox w("Group"); w.setCheckable(true), (200, 100), QPoint(20, 6))
    SPY_CASE(lineEdit, QLineEdit w("text"), (160, 32), QPoint(40, 16))

    // The part has to *look* hovered, not only be told so: how many levels a channel moves.
    void hoverShows()
    {
        const QPalette pal = m_style->theme().palette();
        const auto prep = [&](QStyleOption &o, QStyle::State st) {
            o.rect = QRect(20, 6, 120, 28);
            o.palette = pal;
            o.state = st;
        };
        const int button = shows([&](QStyle *s, QPainter *p, QStyle::State st) {
            QStyleOptionButton o;
            prep(o, st | QStyle::State_Raised);
            o.text = "Hello";
            s->drawControl(QStyle::CE_PushButtonBevel, &o, p, nullptr);
        });
        const int tab = shows([&](QStyle *s, QPainter *p, QStyle::State st) {
            QStyleOptionTab o;
            prep(o, st);
            o.text = "Tab";
            o.shape = QTabBar::RoundedNorth;
            o.position = QStyleOptionTab::Middle;
            s->drawControl(QStyle::CE_TabBarTabShape, &o, p, nullptr);
        });
        const int row = shows([&](QStyle *s, QPainter *p, QStyle::State st) {
            QStyleOptionViewItem o;
            prep(o, st);
            s->drawPrimitive(QStyle::PE_PanelItemViewItem, &o, p, nullptr);
        });
        // A menu row is "hovered" when it is the current one: QMenu says so with State_Selected.
        const int menu = shows([&](QStyle *s, QPainter *p, QStyle::State st) {
            QStyleOptionMenuItem o;
            prep(o,
                 (st & ~QStyle::State_MouseOver) |
                     (st & QStyle::State_MouseOver ? QStyle::State_Selected : QStyle::State_None));
            o.text = "Item";
            o.menuItemType = QStyleOptionMenuItem::Normal;
            s->drawControl(QStyle::CE_MenuItem, &o, p, nullptr);
        });
        qInfo() << "hover levels: button" << button << "tab" << tab << "row" << row << "menu"
                << menu;
        QVERIFY2(button >= 6, "button hover is invisible");
        QVERIFY2(tab >= 6, "tab hover is invisible");
        QVERIFY2(row >= 6, "row hover is invisible");
        QVERIFY2(menu >= 6, "menu row hover is invisible");
    }
    void tabBar()
    {
        QTabBar w;
        w.addTab("One");
        w.addTab("Two");
        w.setCurrentIndex(0);
        styled(m_style, &w);
        w.resize(200, 36);
        Frame f(m_style, &w);
        m_style->control = QStyle::CE_TabBarTabShape; // the bar's own base is "hovered" as a whole
        m_style->rect = w.tabRect(1);
        QVERIFY(hovered(&w, w.tabRect(1).center()));
    }
    void listRow()
    {
        QListWidget w;
        w.addItems({"a", "b", "c"});
        styled(m_style, &w);
        w.resize(200, 120);
        Frame f(m_style, &w);
        QVERIFY(hovered(w.viewport(), QPoint(20, 30)));
    }
    void treeRow()
    {
        QTreeWidget w;
        w.setHeaderLabels({"x"});
        for (const char *n : {"a", "b", "c"})
            w.addTopLevelItem(new QTreeWidgetItem(QStringList(n)));
        styled(m_style, &w);
        w.resize(220, 140);
        Frame f(m_style, &w);
        QVERIFY(hovered(w.viewport(), QPoint(30, 40)));
    }
    void headerSection()
    {
        QTableWidget w(3, 3);
        styled(m_style, &w);
        w.resize(300, 140);
        Frame f(m_style, &w);
        QHeaderView *h = w.horizontalHeader();
        QVERIFY(hovered(h, QPoint(h->sectionViewportPosition(1) + 20, h->height() / 2)));
    }
    void menuRow()
    {
        QMenu w;
        w.addAction("One");
        w.addAction("Two");
        w.addAction("Three");
        styled(m_style, &w);
        w.popup(QPoint(60, 60));
        QVERIFY(QTest::qWaitForWindowExposed(&w));
        const QRect row = w.actionGeometry(w.actions().at(1));
        m_style->control = QStyle::CE_MenuItem;
        m_style->text = "Two";
        QVERIFY(hovered(&w, row.center(), true));
    }
    void menuBarItem()
    {
        QMainWindow mw;
        mw.setStyle(m_style);
        mw.menuBar()->addMenu("File")->addAction("x");
        mw.menuBar()->addMenu("Edit")->addAction("y");
        styled(m_style, &mw);
        mw.resize(300, 120);
        mw.show();
        QVERIFY(QTest::qWaitForWindowExposed(&mw));
        QMenuBar *bar = mw.menuBar();
        m_style->control = QStyle::CE_MenuBarItem;
        m_style->text = "Edit";
        QVERIFY(hovered(bar, bar->actionGeometry(bar->actions().at(1)).center(), true, true));
    }
};

QTEST_MAIN(TestHover)
#include "test-hover.moc"
