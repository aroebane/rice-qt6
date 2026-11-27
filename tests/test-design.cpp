// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest>

#include "rules.h"

using namespace rice;

class DesignTest : public QObject
{
    Q_OBJECT
    static QString soft()
    {
        return QStringLiteral(RICE_SOURCE_DIR "/data/designs/soft.ini");
    }
    static Rules withDesign(const QString &extra = QString())
    {
        qputenv("RICE_QT6_DESIGN_PATH", soft().toLocal8Bit());
        const Rules r = Rules::fromIni(Ini::parse(extra));
        qunsetenv("RICE_QT6_DESIGN_PATH");
        return r;
    }

  private slots:
    void noDesignUsesLegacyRadius()
    {
        const Rules r = Rules::fromIni(Ini::parse("[Shape]\nRadius=6\n"));
        QVERIFY(!r.design.des);
        const Corners c = r.corners(RICEDES_BUTTON);
        for (int i = 0; i < 4; ++i) {
            QCOMPARE(c.kind[i], RICEDES_TR_ROUNDED);
            QCOMPARE(c.size[i], 6.0);
        }
        QCOMPARE(Rules::fromIni(Ini()).corners(RICEDES_BUTTON).kind[0], RICEDES_TR_SHARP);
    }
    void designSetsFamilyCorners()
    {
        const Rules r = withDesign();
        QVERIFY(r.design.des);
        QCOMPARE(r.corners(RICEDES_BUTTON).size[0], 8.0);
        QCOMPARE(r.corners(RICEDES_TAB).kind[0], RICEDES_TR_CAPSULE);
    }
    void legacyRadiusBeatsDesign()
    {
        // soft names no [Shape.input] block, so the config radius wins there; button has its own.
        const Rules r = withDesign("[Shape]\nRadius=2\n");
        QCOMPARE(r.corners(RICEDES_INPUT).size[0], 2.0);
        QCOMPARE(r.corners(RICEDES_BUTTON).size[0], 8.0);
    }
    void configFamilyBlockBeatsLegacy()
    {
        const Rules r = withDesign("[Shape]\nRadius=2\n[Shape.button]\nRadius=5px\n");
        QCOMPARE(r.corners(RICEDES_BUTTON).size[0], 5.0);
    }
    void unknownDesignAppliesNothing()
    {
        qputenv("RICE_QT6_DESIGN_PATH", "/nonexistent/x.ini");
        QStringList problems;
        const Rules r = Rules::fromIni(Ini(), &problems);
        qunsetenv("RICE_QT6_DESIGN_PATH");
        QVERIFY(!r.design.des);
        QVERIFY(!problems.isEmpty());
    }
    void roundedPathIsExact()
    {
        const QPainterPath p = cornerPath(QRectF(0, 0, 20, 10), Corners::uniform(4));
        QVERIFY(p.contains(QPointF(10, 5)));
        QVERIFY(!p.contains(QPointF(0.3, 0.3))); // the cut-away corner
        QVERIFY(p.contains(QPointF(4, 0.5)));
    }
    void chamferIsADiagonal()
    {
        Corners c;
        c.kind[0] = RICEDES_TR_CHAMFERED;
        c.size[0] = 6;
        const QPainterPath p = cornerPath(QRectF(0, 0, 20, 20), c);
        QVERIFY(!p.contains(QPointF(2, 2)));  // beyond the diagonal x+y=6
        QVERIFY(p.contains(QPointF(4, 4)));   // inside it
        QVERIFY(p.contains(QPointF(19, 19))); // the other corners stay sharp
    }
    void capsuleIsHalfTheShortSide()
    {
        Corners c;
        for (int i = 0; i < 4; ++i)
            c.kind[i] = RICEDES_TR_CAPSULE;
        const QPainterPath p = cornerPath(QRectF(0, 0, 40, 10), c);
        QVERIFY(!p.contains(QPointF(0.5, 0.5)));
        QVERIFY(p.contains(QPointF(20, 5)));
        QVERIFY(p.contains(QPointF(1, 5)));
    }
    void oversizedCornersShareOneFactor()
    {
        // 10 + 10 on an edge of 10: every size is halved, so the shape still closes.
        const QPainterPath p = cornerPath(QRectF(0, 0, 10, 10), Corners::uniform(10));
        QVERIFY(p.contains(QPointF(5, 5)));
        QVERIFY(!p.contains(QPointF(0.5, 0.5)));
    }
};

QTEST_GUILESS_MAIN(DesignTest)
#include "test-design.moc"
