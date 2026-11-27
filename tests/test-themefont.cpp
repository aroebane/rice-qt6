// SPDX-License-Identifier: GPL-3.0-or-later
// The platform theme plugin, loaded the way an application loads it: the application font must
// be the theme's general font. Qt reads the palette from a theme but keeps its own 12 pt font
// unless the theme applies it, so asserting on the theme object alone would not catch that.
// The expected size comes in EXPECT_PT; RICE_QT6_CONFIG and QT_PLUGIN_PATH come from CTest.
#include <QFont>
#include <QGuiApplication>
#include <QStyleHints>
#include <cstdio>
#include <cstdlib>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    const double want = qEnvironmentVariable("EXPECT_PT", "0").toDouble();
    const double got = QGuiApplication::font().pointSizeF();
    int status = 0;
    if (got != want) {
        std::fprintf(stderr, "application font is %g pt, expected %g pt\n", got, want);
        status = 1;
    }
    // Qt Quick Controls enable hover only when the platform says to use hover effects, and a
    // theme that does not say so gets none: no hover in any Quick menu, button or list.
    if (!QGuiApplication::styleHints()->useHoverEffects()) {
        std::fprintf(stderr, "the platform theme turns hover effects off\n");
        status = 1;
    }
    // An application that sets its own font after start-up keeps it.
    QFont own = QGuiApplication::font();
    own.setPointSizeF(want + 3);
    QGuiApplication::setFont(own);
    if (QGuiApplication::font().pointSizeF() != want + 3) {
        std::fprintf(stderr, "an application's own font did not stick\n");
        status = 1;
    }
    return status;
}
