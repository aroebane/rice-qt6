// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Dialog {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding, implicitHeaderWidth, implicitFooterWidth)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             contentHeight + topPadding + bottomPadding
                             + (implicitHeaderHeight > 0 ? implicitHeaderHeight + spacing : 0)
                             + (implicitFooterHeight > 0 ? implicitFooterHeight + spacing : 0))
    padding: Rice.padding * 2
    spacing: Rice.spacing
    header: Label {
        text: control.title
        visible: control.title
        elide: Label.ElideRight
        font.bold: true
        padding: Rice.padding * 2
    }
    footer: DialogButtonBox {
        visible: count > 0
    }
    background: Rectangle {
        radius: Rice.radiusFor(Rice.Menu, width, height)
        color: Rice.elevated
        border.width: Rice.borderWidth
        border.color: Rice.border
    }
    T.Overlay.modal: Rectangle { color: Qt.alpha(Rice.scrim, 0.5) }
    T.Overlay.modeless: Rectangle { color: Qt.alpha(Rice.scrim, 0.12) }
}
