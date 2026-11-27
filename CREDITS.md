# Credits

rice-qt6 is distributed under GPL-3.0-or-later (see `LICENSE`, `NOTICE`).

The style and the platform theme are written from scratch. No code, stylesheet text, icon or
other asset of the projects below is copied into rice-qt6. They were read as references, and they
inspired measurements, state behaviour and structure. They are credited here with thanks to
their authors. The licence of each is listed so that a reader can see what it is; none of those
licences applies to rice-qt6.

Each entry gives the upstream repository, the commit that was read and the licence as stated in
that commit.

## Main inspirations

### Qt 6 (`qtbase`)
- Upstream: https://code.qt.io/qt/qtbase.git (commit `40e031d8`, 2026-11-13).
- Licence: SPDX tags per file, mostly `LicenseRef-Qt-Commercial OR LGPL-3.0-only OR
  GPL-2.0-only OR GPL-3.0-only`; some files are `GPL-3.0-only` or `BSD-3-Clause`.
- Inspired: the `QStyle` and platform theme interface, and how Qt Quick Controls selects a style
  and falls back to its Basic style, which the QML types follow.

### Breeze (KDE)
- Upstream: https://github.com/KDE/breeze (commit `3d03086`, 2026-11-12).
- Licence: chosen per file. Its `LICENSES/` folder holds `BSD-3-Clause`, `CC0-1.0`,
  `GPL-2.0-only`, `GPL-2.0-or-later`, `GPL-3.0-only`, `LicenseRef-KDE-Accepted-GPL` and `MIT`; the
  `kstyle/` sources carry `GPL-2.0-or-later` and `MIT` tags.
- Inspired: the colours per control state, computed from the palette roles with `KColorUtils::mix`
  style blending, the metric constants, and the animation duration setting.

### Darkly
- Upstream: https://github.com/Bali10050/Darkly (commit `473e799`, 2026-11-11).
- Licence: GPL-2.0-or-later (a source header and an SPDX tag; `COPYING` is the GPL 2 text).
- Inspired: the colours per control state, computed from the palette roles with fixed blend
  factors, and the per-widget animation engines.

## Dependencies

Linked, not bundled; see `NOTICE`: rice-colors (GPL-3.0-or-later), rice-ini (GPL-3.0-or-later),
Qt 6 (LGPL-3.0-only, or GPL-2.0-only / GPL-3.0-only).
