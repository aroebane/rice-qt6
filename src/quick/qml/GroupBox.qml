// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.GroupBox {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding, implicitLabelWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    spacing: Rice.spacing
    padding: Rice.padding
    topPadding: padding + (implicitLabelWidth > 0 ? implicitLabelHeight + spacing : 0)
    label: Label {
        x: control.leftPadding
        width: control.availableWidth
        text: control.title
        font.bold: true
        elide: Text.ElideRight
        color: control.enabled ? Rice.windowText : Rice.disabledText
    }
    background: Rectangle {
        y: control.topPadding - control.bottomPadding
        width: parent.width
        height: parent.height - control.topPadding + control.bottomPadding
        radius: Rice.radiusFor(Rice.Frame, width, height)
        color: "transparent"
        border.width: Rice.borderWidth
        border.color: Rice.border
    }
}
