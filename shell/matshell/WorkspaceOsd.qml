import QtQuick
import Materialized as M3

// Transient OSD shown when the active workspace changes (panel chips,
// Super+1..4 or matcompctl). Spatial motion uses the M3 expressive spring;
// the fade uses the standard effects duration/easing tokens.
Item {
    id: root
    objectName: "workspaceOsd"
    property bool shown: false
    property var motionSpring: M3.M3Theme.spring("spatialFast")

    function show(workspace) {
        label.text = qsTr("Workspace %1").arg(workspace)
        shown = true
        hideTimer.restart()
    }

    anchors.horizontalCenter: parent.horizontalCenter
    y: 72
    width: pill.implicitWidth
    height: pill.implicitHeight
    opacity: shown ? 1 : 0
    visible: opacity > 0.01
    scale: shown ? 1 : 0.85
    Behavior on opacity {
        NumberAnimation { duration: M3.M3Theme.duration("short4"); easing.type: Easing.Bezier; easing.bezierCurve: M3.M3Theme.easing("emphasizedDecelerate") }
    }
    Behavior on scale {
        NumberAnimation { duration: 220; easing.type: Easing.OutBack; easing.overshoot: 1.4 }
    }

    Rectangle {
        id: pill
        implicitWidth: label.implicitWidth + 40
        implicitHeight: 40
        radius: M3.M3Theme.radius("full")
        color: M3.M3Theme.color("inverseSurface")
        M3.M3Label {
            id: label
            anchors.centerIn: parent
            scale: "labelLarge"
            textColor: M3.M3Theme.color("inverseOnSurface")
        }
    }

    Timer { id: hideTimer; interval: 1400; onTriggered: root.shown = false }
}