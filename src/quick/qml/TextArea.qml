// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.TextArea {
    id: control
    // The look of the field in its state (fill, boundary, label colour, radius): rice-design.
    readonly property var look: Rice.look("text-area", Rice.Input,
        Rice.flags(enabled, hovered, false, false, activeFocus, false, true),
        Rice.base, Rice.border, Rice.text, width, height)
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    color: look.text
    placeholderTextColor: Rice.disabledText
    selectionColor: Rice.container
    selectedTextColor: Rice.containerText
    PlaceholderText {
        x: control.leftPadding
        y: control.topPadding
        width: control.width - (control.leftPadding + control.rightPadding)
        height: control.height - (control.topPadding + control.bottomPadding)
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        visible: !control.length && !control.preeditText && (!control.activeFocus || control.horizontalAlignment !== Qt.AlignHCenter)
        elide: Text.ElideRight
        wrapMode: Text.Wrap
    }
    background: Rectangle {
        implicitWidth: 200
        implicitHeight: Rice.controlHeight * 2
        radius: control.look.radius
        color: control.look.fill
        border.width: control.look.borderWidth
        border.color: control.look.border
    }
}
