// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.DelayButton {
    id: control
    readonly property var look: Rice.look("delay-button", Rice.Button,
        Rice.flags(enabled, hovered, down, false, activeFocus, visualFocus),
        Rice.button, Rice.border, Rice.buttonText, width, height)
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    horizontalPadding: Rice.padding * 2
    contentItem: Text {
        text: control.text
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: control.look.text
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
    background: Rectangle {
        implicitWidth: 80
        implicitHeight: Rice.controlHeight
        radius: control.look.radius
        color: control.look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: control.look.border.a > 0 ? control.look.borderWidth : 0
        border.color: control.look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        Rectangle {
            width: control.progress * parent.width
            height: parent.height
            radius: control.look.radius
            color: Rice.container
        }
    }
}
