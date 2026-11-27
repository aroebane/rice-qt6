// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest>

#include "ini.h"

using rice::Ini;

class TestIni : public QObject
{
    Q_OBJECT
  private slots:
    void basic()
    {
        const Ini i = Ini::parse(QStringLiteral("# c\n; c\n[A]\nk = v \n  x=1\n\n[B]\ny=2\n"));
        QCOMPARE(i.value("A", "k"), QStringLiteral("v"));
        QCOMPARE(i.value("A", "x"), QStringLiteral("1"));
        QCOMPARE(i.value("B", "y"), QStringLiteral("2"));
        QVERIFY(!i.has("B", "k"));
        QVERIFY(i.issues().isEmpty());
    }
    void lastKeyWins()
    {
        QCOMPARE(Ini::parse("[A]\nk=1\nk=2\n").value("A", "k"), QStringLiteral("2"));
    }
    void valueMayContainEquals()
    {
        QCOMPARE(Ini::parse("[A]\nk=a=b\n").value("A", "k"), QStringLiteral("a=b"));
    }
    void inlineCommentsAreNotComments()
    {
        QCOMPARE(Ini::parse("[A]\nk=1 # x\n").value("A", "k"), QStringLiteral("1 # x"));
    }
    void badLines()
    {
        const Ini i = Ini::parse("k=1\n[A\n[B]\nnoequals\n=novalue\nok=1\n");
        QCOMPARE(i.issues().size(), 4);
        QCOMPARE(i.issues().at(0).line, 1);
        QCOMPARE(i.issues().at(1).line, 2);
        QVERIFY(!i.has("B", "noequals"));
        QCOMPARE(i.value("B", "ok"), QStringLiteral("1"));
    }
    void keysAfterBadHeaderBelongToNoSection()
    {
        const Ini i = Ini::parse("[A]\n[bad\nk=1\n");
        QVERIFY(!i.has("A", "k"));
        QCOMPARE(i.issues().size(), 2);
    }
    void crlf()
    {
        QCOMPARE(Ini::parse("[A]\r\nk=1\r\n").value("A", "k"), QStringLiteral("1"));
    }
    void missingFile()
    {
        const Ini i = Ini::load(QStringLiteral("/nonexistent/rice.conf"));
        QVERIFY(!i.has("A", "k"));
        QVERIFY(i.issues().isEmpty());
        QVERIFY(Ini::load(QString()).issues().isEmpty());
    }
    void colors()
    {
        QCOMPARE(*Ini::toColor("#102030"), QColor(0x10, 0x20, 0x30));
        QCOMPARE(Ini::toColor("#80102030")->alpha(), 0x80);
        QCOMPARE(Ini::toColor("#80102030")->red(), 0x10);
        QVERIFY(!Ini::toColor("102030"));
        QVERIFY(!Ini::toColor("#1020"));
        QVERIFY(!Ini::toColor("#gg2030"));
    }
    void scalars()
    {
        QCOMPARE(*Ini::toBool("Yes"), true);
        QCOMPARE(*Ini::toBool("off"), false);
        QVERIFY(!Ini::toBool("maybe"));
        QCOMPARE(*Ini::toInt(" 12 "), 12);
        QVERIFY(!Ini::toInt("1.5"));
        QCOMPARE(*Ini::toDouble("1.5"), 1.5);
        QVERIFY(!Ini::toDouble("x"));
    }
};

QTEST_APPLESS_MAIN(TestIni)
#include "test-ini.moc"
