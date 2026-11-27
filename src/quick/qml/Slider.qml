// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Slider {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitHandleHeight + topPadding + bottomPadding)
    padding: Rice.padding
    handle: Rectangle {
        x: control.leftPadding + (control.horizontal ? control.visualPosition * (control.availableWidth - width) : (control.availableWidth - width) / 2)
        y: control.topPadding + (control.horizontal ? (control.availableHeight - height) / 2 : control.visualPosition * (control.availableHeight - height))
        implicitWidth: Rice.indicatorSize
        implicitHeight: Rice.indicatorSize
        readonly property var look: Rice.look("slider-handle", Rice.Handle,
            Rice.flags(control.enabled, control.hovered, control.pressed, false, control.activeFocus, control.visualFocus),
            Rice.primary, Rice.window, Rice.text, width, height)
        radius: look.radius
        color: look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: Rice.borderWidth + 1
        border.color: look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
    background: Rectangle {
        x: control.leftPadding + (control.horizontal ? 0 : (control.availableWidth - width) / 2)
        y: control.topPadding + (control.horizontal ? (control.availableHeight - height) / 2 : 0)
        implicitWidth: control.horizontal ? 200 : Rice.borderWidth * 4
        implicitHeight: control.horizontal ? Rice.borderWidth * 4 : 200
        width: control.horizontal ? control.availableWidth : implicitWidth
        height: control.horizontal ? implicitHeight : control.availableHeight
        color: Rice.surfaceVariant
        border.width: Rice.borderWidth
        border.color: Rice.border
        Rectangle {
            x: control.horizontal ? 0 : 0
            y: control.horizontal ? 0 : control.visualPosition * parent.height
            width: control.horizontal ? control.position * parent.width : parent.width
            height: control.horizontal ? parent.height : control.position * parent.height
            color: Rice.primary
        }
    }
}
