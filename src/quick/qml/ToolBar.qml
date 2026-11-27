// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.ToolBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    spacing: Rice.spacing
    padding: Rice.padding
    background: Rectangle {
        implicitHeight: Rice.controlHeight
        color: Rice.window
        Rectangle {
            width: parent.width
            height: Rice.borderWidth
            y: control.position === T.ToolBar.Footer ? 0 : parent.height - height
            color: Rice.border
        }
    }
}
