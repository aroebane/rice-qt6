// SPDX-License-Identifier: GPL-3.0-or-later
// The explicit list of widget families. Adding one is: write painters/<name>.cpp
// with installX(Registry&), declare it here, call it below.
#include "registry.h"

namespace rice
{

void installButton(Registry &);
void installField(Registry &);
void installToggle(Registry &);
void installSlider(Registry &);
void installScrollBar(Registry &);
void installTab(Registry &);
void installMenu(Registry &);
void installItemView(Registry &);
void installFrame(Registry &);
void installProgress(Registry &);
void installToolbar(Registry &);
void installMenuBar(Registry &);
void installGlyph(Registry &);
void installExtra(Registry &);

void installAll(Registry &r)
{
    installButton(r);
    installField(r);
    installToggle(r);
    installSlider(r);
    installScrollBar(r);
    installTab(r);
    installMenu(r);
    installItemView(r);
    installFrame(r);
    installProgress(r);
    installToolbar(r);
    installMenuBar(r);
    installGlyph(r);
    installExtra(r);
}

} // namespace rice
