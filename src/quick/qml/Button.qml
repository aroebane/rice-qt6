// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Button {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    horizontalPadding: Rice.padding * 2
    spacing: Rice.spacing
    // Checked and highlighted buttons are tonal containers, as default and checked widget buttons are.
    readonly property bool tonal: checked || highlighted
    // The look of the button in its state: fill, border, label colour, radius and border width.
    readonly property var look: Rice.look("button", Rice.Button,
        Rice.flags(enabled, hovered, down, tonal, activeFocus, visualFocus),
        Rice.button, Rice.border, tonal ? Rice.containerText : Rice.buttonText, width, height)
    icon.width: Rice.indicatorSize
    icon.height: Rice.indicatorSize
    icon.color: look.text
    contentItem: IconLabel {
        spacing: control.spacing
        mirrored: control.mirrored
        display: control.display
        icon: control.icon
        text: control.text
        font: control.font
        color: control.look.text
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
    background: Rectangle {
        implicitWidth: 80
        implicitHeight: Rice.controlHeight
        radius: control.look.radius
        visible: !control.flat || control.down || control.hovered || control.tonal
        color: control.look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: control.look.border.a > 0 ? control.look.borderWidth : 0
        border.color: control.look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
}
