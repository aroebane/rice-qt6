// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.SwipeDelegate {
    id: control
    // A row rests flat; the current one is the tonal container (the profile's select slots).
    readonly property var rowLook: Rice.look("swipe-delegate", Rice.Row,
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
        spacing: control.spacing
        mirrored: control.mirrored
        display: control.display
        alignment: Qt.AlignLeft
        icon: control.icon
        text: control.text
        font: control.font
        color: rowLook.text
    }
    background: Rectangle {
        implicitHeight: Rice.controlHeight
        radius: control.rowLook.radius
        color: control.rowLook.fill
        border.width: control.rowLook.border.a > 0 ? control.rowLook.borderWidth : 0
        border.color: control.rowLook.border
    }
}
