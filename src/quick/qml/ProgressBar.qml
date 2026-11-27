// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.ProgressBar {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    contentItem: Item {
        implicitWidth: 200
        implicitHeight: Rice.borderWidth * 6
        Rectangle {
            width: control.indeterminate ? parent.width * 0.3 : control.visualPosition * parent.width
            height: parent.height
            color: Rice.primary
            SequentialAnimation on x {
                running: control.indeterminate && control.visible
                loops: Animation.Infinite
                NumberAnimation { from: 0; to: control.width * 0.7; duration: 1000 }
                NumberAnimation { from: control.width * 0.7; to: 0; duration: 1000 }
            }
        }
    }
    background: Rectangle {
        implicitHeight: Rice.borderWidth * 6
        radius: Rice.radiusFor(Rice.Frame, width, height)
        color: Rice.surfaceVariant
        border.width: Rice.borderWidth
        border.color: Rice.border
    }
}
