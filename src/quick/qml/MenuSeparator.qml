// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.MenuSeparator {
    padding: Rice.padding / 2
    contentItem: Rectangle {
        implicitWidth: 120
        implicitHeight: Rice.borderWidth
        color: Rice.border
    }
}
