// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.ToolSeparator {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    verticalPadding: Rice.padding * 2
    contentItem: Rectangle {
        implicitWidth: control.vertical ? Rice.borderWidth : Rice.controlHeight
        implicitHeight: control.vertical ? Rice.controlHeight : Rice.borderWidth
        color: Rice.border
    }
}
