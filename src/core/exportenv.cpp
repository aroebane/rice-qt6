// SPDX-License-Identifier: GPL-3.0-or-later
#include "exportenv.h"

#include <QDir>
#include <QFileInfo>

namespace rice
{

namespace
{

struct Variable {
    const char *name;
    // Files (globs allowed) that some listed directory must contain, each.
    QStringList needs;
};

const QList<Variable> &variables()
{
    static const QList<Variable> v = {
        {"QT_PLUGIN_PATH", {"platformthemes/rice.so", "styles/rice.so"}},
        {"QML2_IMPORT_PATH", {"rice/qmldir"}},
        {"LD_LIBRARY_PATH", {"librice-colors.so*", "librice-ini.so*"}},
    };
    return v;
}

bool holds(const QDir &dir, const QString &pattern)
{
    const QFileInfo rel(pattern);
    const QDir inner(dir.filePath(rel.path()));
    return !inner.entryList({rel.fileName()}, QDir::Files | QDir::NoDotAndDotDot).isEmpty();
}

} // namespace

ExportEnv buildExportEnv(const Ini &config)
{
    ExportEnv out;
    const QString section = QStringLiteral("Export");
    QStringList lines = {QStringLiteral("QT_QPA_PLATFORMTHEME=rice"),
                         QStringLiteral("QT_STYLE_OVERRIDE=rice"),
                         QStringLiteral("QT_QUICK_CONTROLS_STYLE=rice")};

    QStringList names;
    for (const Variable &var : variables())
        names << QLatin1String(var.name);
    for (const auto &e : config.keys())
        if (e.first == section && !names.contains(e.second))
            out.errors << QStringLiteral("[Export] %1 is unknown; expected %2")
                              .arg(e.second, names.join(QStringLiteral(", ")));

    for (const Variable &var : variables()) {
        const QString key = QLatin1String(var.name);
        const QString raw = config.value(section, key).trimmed();
        if (raw.isEmpty()) {
            out.errors << QStringLiteral("[Export] %1 is not set").arg(key);
            continue;
        }
        QStringList dirs;
        for (QString entry : raw.split(QLatin1Char(':'), Qt::SkipEmptyParts)) {
            entry = entry.trimmed();
            if (entry == QLatin1String("~") || entry.startsWith(QLatin1String("~/")))
                entry = QDir::homePath() + entry.mid(1);
            if (!QDir::isAbsolutePath(entry)) {
                out.errors
                    << QStringLiteral("[Export] %1: '%2' is not an absolute path").arg(key, entry);
                continue;
            }
            const QString clean = QDir::cleanPath(entry);
            if (!QFileInfo(clean).isDir()) {
                out.errors << QStringLiteral("[Export] %1: %2 is not a directory").arg(key, clean);
                continue;
            }
            if (!dirs.contains(clean))
                dirs << clean;
        }
        for (const QString &need : var.needs) {
            bool found = false;
            for (const QString &d : std::as_const(dirs))
                found = found || holds(QDir(d), need);
            if (!found && !dirs.isEmpty())
                out.errors << QStringLiteral("[Export] %1: none of its directories holds %2")
                                  .arg(key, need);
        }
        if (!dirs.isEmpty())
            lines << key + QLatin1Char('=') + dirs.join(QLatin1Char(':'));
    }
    if (out.ok())
        out.lines = lines;
    return out;
}

QString exportEnvPath(const QString &configPath)
{
    return QFileInfo(configPath).absoluteDir().filePath(QStringLiteral("rice-qt6.env"));
}

} // namespace rice
