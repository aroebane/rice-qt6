// SPDX-License-Identifier: GPL-3.0-or-later
#include <QtTest>

#include "exportenv.h"

using rice::buildExportEnv;
using rice::Ini;

class TestExportEnv : public QObject
{
    Q_OBJECT
    QTemporaryDir dir;

    void touch(const QString &rel)
    {
        const QString p = dir.filePath(rel);
        QVERIFY(QDir().mkpath(QFileInfo(p).path()));
        QFile f(p);
        QVERIFY(f.open(QIODevice::WriteOnly));
    }
    QString ini(const QString &plugins, const QString &qml, const QString &libs) const
    {
        return QStringLiteral(
                   "[Export]\nQT_PLUGIN_PATH=%1\nQML2_IMPORT_PATH=%2\nLD_LIBRARY_PATH=%3\n")
            .arg(plugins, qml, libs);
    }

  private slots:
    void init()
    {
        QVERIFY(dir.isValid());
        touch("p/platformthemes/rice.so");
        touch("p/styles/rice.so");
        touch("q/rice/qmldir");
        touch("l/librice-colors.so.0");
        touch("l/librice-ini.so.0");
    }
    void validExportWritesAbsolutePathsAndSelectors()
    {
        const auto env = buildExportEnv(
            Ini::parse(ini(dir.filePath("p"), dir.filePath("q"), dir.filePath("l"))));
        QVERIFY2(env.ok(), qPrintable(env.errors.join('\n')));
        QVERIFY(env.lines.contains("QT_QPA_PLATFORMTHEME=rice"));
        QVERIFY(env.lines.contains("QT_PLUGIN_PATH=" + dir.filePath("p")));
    }
    void anythingMissingWritesNothing()
    {
        const auto env = buildExportEnv(
            Ini::parse(ini(dir.filePath("p"), dir.filePath("nope"), dir.filePath("l"))));
        QVERIFY(!env.ok());
        QVERIFY(env.lines.isEmpty());
    }
    void relativeEntriesAreRejected()
    {
        const auto env =
            buildExportEnv(Ini::parse(ini("plugins", dir.filePath("q"), dir.filePath("l"))));
        QVERIFY(!env.ok());
        QVERIFY(env.errors.join('\n').contains("absolute"));
    }
    void aDirectoryWithoutTheArtifactIsRejected()
    {
        QVERIFY(QDir().mkpath(dir.filePath("empty")));
        const auto env = buildExportEnv(
            Ini::parse(ini(dir.filePath("empty"), dir.filePath("q"), dir.filePath("l"))));
        QVERIFY(!env.ok());
        QVERIFY(env.errors.join('\n').contains("rice.so"));
    }
    void artifactsMaySpanSeveralEntries()
    {
        touch("p2/styles/rice.so");
        QDir(dir.filePath("p")).removeRecursively(); // themes only in p, style only in p2
        touch("p/platformthemes/rice.so");
        const auto env = buildExportEnv(
            Ini::parse(ini(dir.filePath("p") + ":" + dir.filePath("p2") + ":" + dir.filePath("p"),
                           dir.filePath("q"),
                           dir.filePath("l"))));
        QVERIFY2(env.ok(), qPrintable(env.errors.join('\n')));
        QVERIFY(env.lines.contains("QT_PLUGIN_PATH=" + dir.filePath("p") + ":" +
                                   dir.filePath("p2"))); // deduplicated
    }
    void aTypoedKeyIsAnError()
    {
        const auto env = buildExportEnv(Ini::parse(
            ini(dir.filePath("p"), dir.filePath("q"), dir.filePath("l")) + "QT_PLUG_PATH=/x\n"));
        QVERIFY(!env.ok());
        QVERIFY(env.errors.join('\n').contains("QT_PLUG_PATH is unknown"));
    }
    void unsetVariableIsReported()
    {
        const auto env = buildExportEnv(Ini::parse("[Export]\n"));
        QCOMPARE(env.errors.size(), 3);
    }
};

QTEST_MAIN(TestExportEnv)
#include "test-exportenv.moc"
