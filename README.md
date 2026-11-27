# rice-qt6

A Qt 6 theme engine: two compiled plugins, both keyed `rice`, built from one config.

- `platformthemes/rice.so`: palette, fonts, style name, icon theme, color scheme.
  Uses Qt private headers, so rebuild it for each Qt minor release.
- `styles/rice.so`: `RiceStyle`, a `QCommonStyle` that draws widgets from rules
  (radius, border width, focus ring, colors). No animations, no external theme engine.
- `qml/rice`: a Qt Quick Controls style that reads the same colors.
- `rice-qt6-env`: checks the install and writes the environment file.

## Build

    make            # configure and build into .build
    make check      # build, run the tests, format check, lint

Needs Qt 6.5+, CMake, Ninja, and `rice-colors` and `rice-ini` (found with pkg-config;
set `PKG_CONFIG_PATH` if they are installed outside the default prefixes).
Set `RICE_RENDER_DIR=<dir>` when running `test-render` to also write PNGs.

## Install

    make install                 # PREFIX defaults to ~/.local
    make install PREFIX=<dir>
    make uninstall PREFIX=<dir>

Everything goes under `PREFIX` (plugins and QML module in `lib/rice-qt6/`,
`bin/rice-qt6-env`, samples in `share/rice-qt6/`). Nothing is written to system
directories or to your config, and no sudo is needed.

## Use

Widgets:

    QT_PLUGIN_PATH=<prefix>/lib/rice-qt6/plugins LD_LIBRARY_PATH=<prefix>/lib \
      QT_QPA_PLATFORMTHEME=rice QT_STYLE_OVERRIDE=rice <app>

Quick Controls: add `QML2_IMPORT_PATH=<prefix>/lib/rice-qt6/qml QT_QUICK_CONTROLS_STYLE=rice`.

## Environment file

List the directories in `qt6.conf`, as absolute paths separated by `:`:

    [Export]
    QT_PLUGIN_PATH=<prefix>/lib/rice-qt6/plugins
    QML2_IMPORT_PATH=<prefix>/lib/rice-qt6/qml
    LD_LIBRARY_PATH=<prefix>/lib

`rice-qt6-env [--config FILE] [--out FILE|-]` checks that each directory exists and holds
the plugins, QML module and libraries, then writes `rice-qt6.env` atomically (or writes
nothing and exits non-zero). It adds the selectors itself (`QT_QPA_PLATFORMTHEME`,
`QT_STYLE_OVERRIDE`, `QT_QUICK_CONTROLS_STYLE`). Source the file or have your session
manager prepend the directories to its existing values. An unknown key in `[Export]`
is an error.

## Config

`$RICE_QT6_CONFIG`, else `$XDG_CONFIG_HOME/rice/qt6.conf`. Systemd-style INI;
see `data/qt6.conf` (every value there is the built-in default). Set
`RICE_QT6_DEBUG=1` to print config problems, including unknown keys per section.

## Palette file

Colors come from a palette file, the base layer: `[Source] Path=` (default
`qt6-palette.ini` beside the config; a relative path resolves against the config's
folder). `[Colors]` in `qt6.conf` overrides it key by key. A missing or invalid palette
falls back to built-in defaults. Apps read both once at startup.
See `data/qt6-palette.ini` for a hand-written example.

- `[Palette]` holds thirteen roles: `background`, `surface`, `surfaceVariant`,
  `elevated`, `text`, `textMuted`, `accent`, `positive`, `warning`, `negative`,
  `outline`, `focus`, `scrim`. They are required for a full theme.
- `[Control]` is optional. It holds derived roles (`primary`, `primaryText`,
  `primaryHover`, `container`, `containerText`, `current*`, `outline`, `muted`,
  `disabledText`, and so on; the list is `Rules::controlRoles()`). A key that is
  present wins. A key that is absent is derived by the engine, so a plain `[Palette]`
  still gives a consistent theme.

## Adding a widget family

Write `src/style/painters/<name>.cpp` with `void installX(Registry &)`, declare
and call it in `painters/all.cpp`. A painter returns `false` to fall back to
`QCommonStyle`. No literal geometry numbers: read them from `Rules::Shape`.
