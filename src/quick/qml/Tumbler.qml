// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.Tumbler {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    delegate: Text {
        required property var modelData
        required property int index
        text: modelData
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: Rice.text
        opacity: 1.0 - Math.abs(T.Tumbler.displacement) / (control.visibleItemCount / 2)
    }
    contentItem: ListView {
        implicitWidth: Rice.controlHeight * 2
        implicitHeight: Rice.controlHeight * 3
        model: control.model
        delegate: control.delegate
        snapMode: ListView.SnapToItem
        highlightRangeMode: ListView.StrictlyEnforceRange
        preferredHighlightBegin: height / 2 - (height / control.visibleItemCount / 2)
        preferredHighlightEnd: height / 2 + (height / control.visibleItemCount / 2)
        clip: true
        currentIndex: control.currentIndex
        onCurrentIndexChanged: if (currentIndex !== control.currentIndex) control.currentIndex = currentIndex
    }
    background: Rectangle {
        radius: Rice.radiusFor(Rice.Frame, width, height)
        color: "transparent"
        border.width: Rice.borderWidth
        border.color: Rice.border
    }
}
