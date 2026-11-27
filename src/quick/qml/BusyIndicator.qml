// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.BusyIndicator {
    id: control
    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)
    padding: Rice.padding
    contentItem: Item {
        implicitWidth: Rice.controlHeight
        implicitHeight: Rice.controlHeight
        opacity: control.running ? 1 : 0
        Item {
            id: spinner
            anchors.fill: parent
            RotationAnimator on rotation {
                running: control.running && control.visible
                from: 0
                to: 360
                duration: 1000
                loops: Animation.Infinite
            }
            Repeater {
                model: 8
                delegate: Rectangle {
                    required property int index
                    readonly property real dot: Math.max(Rice.borderWidth * 2, spinner.width / 8)
                    x: spinner.width / 2 - width / 2
                    y: spinner.height / 2 - height / 2
                    width: dot
                    height: dot
                    radius: width / 2
                    color: Rice.primary
                    opacity: (index + 1) / 8
                    transform: [
                        Translate { y: -(spinner.height / 2 - dot / 2) },
                        Rotation { angle: index * 45; origin.x: dot / 2; origin.y: dot / 2 }
                    ]
                }
            }
        }
    }
}
