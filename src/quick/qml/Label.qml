// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Label {
    color: enabled ? Rice.windowText : Rice.disabledText
    linkColor: Rice.primary
}
