// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T
import rice

T.SplitView {
    id: control
    handle: Rectangle {
        implicitWidth: control.orientation === Qt.Horizontal ? Rice.spacing : control.width
        implicitHeight: control.orientation === Qt.Horizontal ? control.height : Rice.spacing
        readonly property var look: Rice.look("split-view-handle", Rice.Handle,
            Rice.flags(control.enabled, T.SplitHandle.hovered, T.SplitHandle.pressed, false, false, false),
            T.SplitHandle.hovered || T.SplitHandle.pressed ? Rice.surfaceVariant : Rice.border,
            Rice.border, Rice.text, width, height)
        color: look.fill
        Behavior on color { enabled: Rice.motionDuration > 0; ColorAnimation { duration: Rice.motionDuration } }
    }
}
