// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Frame {
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    background: Rectangle {
        radius: Rice.radiusFor(Rice.Frame, width, height)
        color: "transparent"
        border.width: Rice.borderWidth
        border.color: Rice.border
    }
}
