// The QStyle enumerators an element is drawn or sized through, from the element manifests.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "elements.h"

namespace rice
{

enum class HookKind { Primitive, Control, Complex, Contents };

// The element a QStyle enumerator (a PE_, CE_, CC_ or CT_ value) belongs to, or null. Every
// hook belongs to one element at most. Generated from the manifests by elements.py.
const ElementDef *elementForHook(HookKind kind, int value);

} // namespace rice
