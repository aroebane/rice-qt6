// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T
import rice

T.Switch {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding, implicitIndicatorHeight + topPadding + bottomPadding)
    padding: Rice.padding
    spacing: Rice.spacing
    indicator: Rectangle {
        implicitWidth: Rice.indicatorSize * 2
        implicitHeight: Rice.indicatorSize
        x: control.text ? (control.mirrored ? control.width - width - control.rightPadding : control.leftPadding) : control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        readonly property var look: Rice.look("switch-indicator", Rice.Switch,
            Rice.flags(control.enabled, control.hovered, control.down, control.checked, control.activeFocus, control.visualFocus),
            Rice.base, Rice.border, Rice.windowText, width, height)
        radius: look.radius
        color: look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: Rice.borderWidth
        border.color: look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        Rectangle {
            width: parent.height - Rice.borderWidth * 4
            height: width
            y: Rice.borderWidth * 2
            x: control.visualPosition * (parent.width - width - Rice.borderWidth * 4) + Rice.borderWidth * 2
            radius: Math.min(parent.look.radius, width / 2)
            color: control.checked ? parent.look.mark : Rice.text
        }
    }
    contentItem: Text {
        leftPadding: control.indicator && !control.mirrored ? control.indicator.width + control.spacing : 0
        rightPadding: control.indicator && control.mirrored ? control.indicator.width + control.spacing : 0
        text: control.text
        font: control.font
        verticalAlignment: Text.AlignVCenter
        color: control.enabled ? Rice.windowText : Rice.disabledText
    }
}
