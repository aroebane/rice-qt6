// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.SpinBox {
    id: control
    readonly property var look: Rice.look("spin-box", Rice.Input,
        Rice.flags(enabled, hovered, false, false, activeFocus, false, true),
        Rice.base, Rice.border, Rice.text, width, height)
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentItem.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    leftPadding: padding + (control.mirrored ? up.indicator.width : down.indicator.width)
    rightPadding: padding + (control.mirrored ? down.indicator.width : up.indicator.width)
    validator: IntValidator {
        locale: control.locale.name
        bottom: Math.min(control.from, control.to)
        top: Math.max(control.from, control.to)
    }
    contentItem: TextInput {
        text: control.displayText
        font: control.font
        color: control.look.text
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        selectionColor: Rice.container
        selectedTextColor: Rice.containerText
        horizontalAlignment: Qt.AlignHCenter
        verticalAlignment: Qt.AlignVCenter
        readOnly: !control.editable
        validator: control.validator
        inputMethodHints: control.inputMethodHints
    }
    up.indicator: Rectangle {
        x: control.mirrored ? 0 : control.width - width
        height: control.height
        implicitWidth: Rice.controlHeight
        implicitHeight: Rice.controlHeight
        radius: Rice.radiusFor(Rice.Input, width, height)
        // Invisible until pointed at; the wash and an [Element] fill follow rice-design.
        readonly property var look: Rice.look("spin-box-up-indicator", Rice.Handle,
            Rice.flags(control.enabled, control.up.hovered, control.up.pressed, false, false, false),
            Rice.base, Rice.border, Rice.text, width, height)
        color: control.enabled && look.fill !== Rice.base ? look.fill : "transparent"
        Item {
            anchors.centerIn: parent
            width: Rice.indicatorSize / 2
            height: width
            Rectangle { anchors.centerIn: parent; width: parent.width; height: Rice.borderWidth * 2; color: control.enabled ? Rice.text : Rice.disabledText }
            Rectangle { anchors.centerIn: parent; width: Rice.borderWidth * 2; height: parent.height; color: control.enabled ? Rice.text : Rice.disabledText }
        }
    }
    down.indicator: Rectangle {
        x: control.mirrored ? control.width - width : 0
        height: control.height
        implicitWidth: Rice.controlHeight
        implicitHeight: Rice.controlHeight
        radius: Rice.radiusFor(Rice.Input, width, height)
        // Invisible until pointed at; the wash and an [Element] fill follow rice-design.
        readonly property var look: Rice.look("spin-box-down-indicator", Rice.Handle,
            Rice.flags(control.enabled, control.down.hovered, control.down.pressed, false, false, false),
            Rice.base, Rice.border, Rice.text, width, height)
        color: control.enabled && look.fill !== Rice.base ? look.fill : "transparent"
        Item {
            anchors.centerIn: parent
            width: Rice.indicatorSize / 2
            height: width
            Rectangle { anchors.centerIn: parent; width: parent.width; height: Rice.borderWidth * 2; color: control.enabled ? Rice.text : Rice.disabledText }
        }
    }
    background: Rectangle {
        implicitWidth: 120
        implicitHeight: Rice.controlHeight
        radius: control.look.radius
        color: control.look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
        border.width: control.look.borderWidth
        border.color: control.look.border
        Behavior on border.color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
}
