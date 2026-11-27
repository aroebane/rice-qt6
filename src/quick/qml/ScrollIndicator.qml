// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.ScrollIndicator {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    contentItem: Rectangle {
        implicitWidth: Rice.borderWidth * 2
        implicitHeight: Rice.borderWidth * 2
        radius: width / 2
        color: Rice.border
        visible: control.size < 1.0
        opacity: control.active ? 0.8 : 0
    }
}
