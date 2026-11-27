// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Drawer {
    id: control
    parent: T.Overlay.overlay
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    topPadding: SafeArea.margins.top + (edge === Qt.BottomEdge)
    leftPadding: SafeArea.margins.left + (edge === Qt.RightEdge)
    rightPadding: SafeArea.margins.right + (edge === Qt.LeftEdge)
    bottomPadding: SafeArea.margins.bottom + (edge === Qt.TopEdge)
    // The slide is the popup's position moving 0 -> 1: without a transition the drawer opens but never
    // leaves its closed position. Its length is the theme's [Motion] duration (0 = it just appears).
    enter: Transition { NumberAnimation { duration: Rice.motionDuration } }
    exit: Transition { NumberAnimation { duration: Rice.motionDuration } }
    background: Rectangle {
        color: Rice.elevated
        Rectangle {
            readonly property bool horizontal: control.edge === Qt.LeftEdge || control.edge === Qt.RightEdge
            width: horizontal ? Rice.borderWidth : parent.width
            height: horizontal ? parent.height : Rice.borderWidth
            x: control.edge === Qt.LeftEdge ? parent.width - width : 0
            y: control.edge === Qt.TopEdge ? parent.height - height : 0
            color: Rice.border
        }
    }
    T.Overlay.modal: Rectangle { color: Qt.alpha(Rice.scrim, 0.5) }
    T.Overlay.modeless: Rectangle { color: Qt.alpha(Rice.scrim, 0.12) }
}
