// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.TextField {
    id: control
    // The look of the field in its state (fill, boundary, label colour, radius): rice-design.
    readonly property var look: Rice.look("text-field", Rice.Input,
        Rice.flags(enabled, hovered, false, false, activeFocus, false, true),
        Rice.base, Rice.border, Rice.text, width, height)
    implicitWidth: implicitBackgroundWidth + leftInset + rightInset
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    leftPadding: padding + 2
    color: look.text
    placeholderTextColor: Rice.disabledText
    selectionColor: Rice.container
    selectedTextColor: Rice.containerText
    verticalAlignment: TextInput.AlignVCenter
    PlaceholderText {
        x: control.leftPadding
        y: control.topPadding
        width: control.width - (control.leftPadding + control.rightPadding)
        height: control.height - (control.topPadding + control.bottomPadding)
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        verticalAlignment: control.verticalAlignment
        visible: !control.length && !control.preeditText && (!control.activeFocus || control.horizontalAlignment !== Qt.AlignHCenter)
        elide: Text.ElideRight
    }
    background: Rectangle {
        implicitWidth: 200
        implicitHeight: Rice.controlHeight
        radius: control.look.radius
        color: control.look.fill
        border.width: control.look.borderWidth
        border.color: control.look.border
    }
}
