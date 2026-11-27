// SPDX-License-Identifier: GPL-3.0-or-later
#include "elements.h"

namespace rice
{

const ElementDef *findElement(const QString &id)
{
    const QByteArray name = id.toLatin1();
    for (unsigned i = 0; i < elementDefCount; ++i)
        if (name == elementDefs[i].id)
            return &elementDefs[i];
    return nullptr;
}

} // namespace rice
