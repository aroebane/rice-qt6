// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Popup {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, contentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    background: Rectangle {
        radius: Rice.radiusFor(Rice.Menu, width, height)
        color: Rice.elevated
        border.width: Rice.borderWidth
        border.color: Rice.border
    }
    T.Overlay.modal: Rectangle { color: Qt.alpha(Rice.scrim, 0.5) }
    T.Overlay.modeless: Rectangle { color: Qt.alpha(Rice.scrim, 0.12) }
}
