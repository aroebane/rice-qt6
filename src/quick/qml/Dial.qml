// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Dial {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitBackgroundWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitBackgroundHeight + topPadding + bottomPadding)
    padding: Rice.padding
    background: Rectangle {
        // The groove is a field-like surface: it keeps its fill and moves its boundary (rice-design).
        readonly property var look: Rice.look("dial-background", Rice.Input,
            Rice.flags(control.enabled, control.hovered, false, false, control.activeFocus, control.visualFocus),
            Rice.surfaceVariant, Rice.border, Rice.text, width, height)
        x: control.width / 2 - width / 2
        y: control.height / 2 - height / 2
        implicitWidth: Rice.controlHeight * 2
        implicitHeight: Rice.controlHeight * 2
        width: Math.max(64, Math.min(control.width, control.height))
        height: width
        radius: width / 2
        color: look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: look.borderWidth
        border.color: look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
    handle: Rectangle {
        id: handleItem
        x: control.background.x + control.background.width / 2 - width / 2
        y: control.background.y + control.background.height / 2 - height / 2
        implicitWidth: Rice.indicatorSize
        implicitHeight: Rice.indicatorSize
        radius: width / 2
        readonly property var look: Rice.look("dial-handle", Rice.Handle,
            Rice.flags(control.enabled, control.hovered, control.pressed, false, control.activeFocus, control.visualFocus),
            Rice.primary, Rice.window, Rice.text, width, height)
        color: look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: Rice.borderWidth + 1
        border.color: look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        transform: [
            Translate { y: -Math.min(control.background.width, control.background.height) * 0.4 + handleItem.height / 2 },
            Rotation { angle: control.angle; origin.x: handleItem.width / 2; origin.y: handleItem.height / 2 }
        ]
    }
}
