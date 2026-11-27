// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.MenuItem {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    horizontalPadding: Rice.padding * 2
    spacing: Rice.spacing
    readonly property bool active: control.highlighted || control.down
    // The current item is the hover wash of the menu (the profile's select slots replace it).
    readonly property var look: Rice.look("menu-item", Rice.MenuItem,
        Rice.flags(enabled, hovered, down, active, activeFocus, visualFocus),
        "transparent", "transparent", Rice.text, width, height)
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
    arrow: Text {
        x: control.mirrored ? control.padding : control.width - width - control.padding
        y: control.topPadding + (control.availableHeight - height) / 2
        visible: control.subMenu
        text: "›"
        font: control.font
        color: control.look.text
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
    indicator: Text {
        x: control.mirrored ? control.width - width - control.padding : control.padding
        y: control.topPadding + (control.availableHeight - height) / 2
        visible: control.checkable && control.checked
        text: "✓"
        font: control.font
        color: control.look.text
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
