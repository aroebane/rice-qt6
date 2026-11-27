// The toolkit environment an engine needs, from the [Export] block of its config.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>
#include <QStringList>

#include "ini.h"

namespace rice
{

// Either the env file's lines (KEY=value, absolute paths only) or the reasons it cannot
// be written. Nothing is half-valid: one miss and `lines` stays empty.
struct ExportEnv {
    QStringList lines;
    QStringList errors;
    bool ok() const
    {
        return errors.isEmpty();
    }
};

// [Export] lists directories per variable, ':' separated:
//   QT_PLUGIN_PATH, QML2_IMPORT_PATH, LD_LIBRARY_PATH.
// Each entry must be absolute (a leading ~/ is expanded here, because systemd will not),
// exist, and between them the entries must hold what the engine loads (the plugin .so
// files, the QML module, the shared libraries). The selectors (platform theme, style)
// are the engine's own and are written here, never listed.
ExportEnv buildExportEnv(const Ini &config);

// Where the env file goes by default: rice-qt6.env beside the config.
QString exportEnvPath(const QString &configPath);

} // namespace rice
