// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.MenuBarItem {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    horizontalPadding: Rice.padding * 2
    spacing: Rice.spacing
    // As the widget menu bar: an entry the pointer or the keyboard has reached takes the hover
    // wash; it is the selected look only while pressed or while its menu is open.
    readonly property bool open: control.down || (control.menu && control.menu.visible)
    readonly property var look: Rice.look("menu-bar-item", Rice.MenuBarItem,
        Rice.flags(enabled, hovered || highlighted, down, open, activeFocus, visualFocus),
        "transparent", "transparent", Rice.windowText, width, height)
    icon.width: Rice.indicatorSize
    icon.height: Rice.indicatorSize
    icon.color: look.text
    contentItem: IconLabel {
        spacing: control.spacing
        mirrored: control.mirrored
        display: control.display
        alignment: Qt.AlignLeft
        icon: control.icon
        text: control.text
        font: control.font
        color: look.text
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
    background: Rectangle {
        implicitHeight: Rice.controlHeight
        radius: control.look.radius
        color: control.look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: control.look.border.a > 0 ? control.look.borderWidth : 0
        border.color: control.look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
}
