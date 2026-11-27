// The element manifests (data/element-hooks.yaml and element-hooks-quick.yaml) as a table, for
// [Element.<id>]. The table is generated at build time by elements.py.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

namespace rice
{

enum ElementLayer : unsigned { LayerWidgets = 1, LayerQuick = 2 };

struct ElementDef {
    const char *id;
    const char *const *hooks; // the manifest's hooks, ended by a null entry
    unsigned layers;          // ElementLayer bits: the layers that have this id
};

extern const ElementDef elementDefs[];
extern const unsigned elementDefCount;

// The manifest entry named id, or null.
const ElementDef *findElement(const QString &id);

} // namespace rice
