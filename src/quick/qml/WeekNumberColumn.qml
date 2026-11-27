// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Templates as T
import rice

T.AbstractWeekNumberColumn {
    id: control

    implicitWidth: Math.max(background ? background.implicitWidth : 0,
                            contentItem.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(background ? background.implicitHeight : 0,
                             contentItem.implicitHeight + topPadding + bottomPadding)

    spacing: Rice.spacing
    leftPadding: Rice.spacing
    rightPadding: Rice.spacing
    font.bold: true

    delegate: Text {
        required property int weekNumber
        text: weekNumber
        font: control.font
        color: control.enabled ? Rice.windowText : Rice.disabledText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    contentItem: Column {
        spacing: control.spacing
        Repeater {
            model: control.source
            delegate: control.delegate
        }
    }
}
