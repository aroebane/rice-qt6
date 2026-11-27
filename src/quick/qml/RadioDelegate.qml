// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.RadioDelegate {
    id: control
    // A row rests flat; the current one is the tonal container (the profile's select slots).
    readonly property var rowLook: Rice.look("radio-delegate", Rice.Row,
        Rice.flags(enabled, hovered, down, active, activeFocus, visualFocus),
        "transparent", "transparent", Rice.text, width, height)
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    padding: Rice.padding
    horizontalPadding: Rice.padding * 2
    spacing: Rice.spacing
    readonly property bool active: control.highlighted || control.down
    icon.width: Rice.indicatorSize
    icon.height: Rice.indicatorSize
    icon.color: rowLook.text
    contentItem: IconLabel {
        leftPadding: !control.mirrored ? 0 : control.indicator.width + control.spacing
        rightPadding: control.mirrored ? 0 : control.indicator.width + control.spacing
        spacing: control.spacing
        mirrored: control.mirrored
        display: control.display
        alignment: Qt.AlignLeft
        icon: control.icon
        text: control.text
        font: control.font
        color: rowLook.text
    }
    indicator: Rectangle {
        implicitWidth: Rice.indicatorSize
        implicitHeight: Rice.indicatorSize
        x: control.mirrored ? control.leftPadding : control.width - width - control.rightPadding
        y: control.topPadding + (control.availableHeight - height) / 2
        readonly property var look: Rice.look("radio-delegate-indicator", Rice.Radio,
            Rice.flags(control.enabled, control.hovered, control.down, control.checked, control.activeFocus, control.visualFocus),
            Rice.base, Rice.border, Rice.windowText, width, height)
        radius: look.radius
        color: look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: Rice.borderWidth
        border.color: look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        Rectangle { visible: control.checked; anchors.centerIn: parent; width: parent.width / 2; height: width; radius: Rice.radiusFor(Rice.Radio, width, height); color: parent.look.mark }
    }
    background: Rectangle {
        implicitHeight: Rice.controlHeight
        radius: control.rowLook.radius
        color: control.rowLook.fill
        border.width: control.rowLook.border.a > 0 ? control.rowLook.borderWidth : 0
        border.color: control.rowLook.border
    }
}
