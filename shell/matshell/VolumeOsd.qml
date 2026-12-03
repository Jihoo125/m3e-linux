import QtQuick
import Materialized as M3

// Transient OSD for volume and brightness changes, shown on the OVERLAY surface
// above application windows. Triggered by real DeviceBackend property changes
// (PipeWire volume / kernel backlight), not by simulated values.
Item {
    id: root
    objectName: "volumeOsd"
    property bool shown: false
    property int percent: 0
    property bool muted: false
    property string kind: "volume" // "volume" or "brightness"

    function show(pct, isMuted) {
        percent = pct
        muted = isMuted
        shown = true
        hideTimer.restart()
    }

    anchors.horizontalCenter: parent.horizontalCenter
    y: parent.height - 120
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
        implicitWidth: row.implicitWidth + 40
        implicitHeight: 48
        radius: M3.M3Theme.radius("full")
        color: M3.M3Theme.color("inverseSurface")
        Row {
            id: row
            anchors.centerIn: parent
            spacing: 12
            M3.M3Label {
                text: root.kind === "brightness" ? "☀" : (root.muted ? "🔇" : "🔊")
                scale: "titleMedium"
                textColor: M3.M3Theme.color("inverseOnSurface")
                anchors.verticalCenter: parent.verticalCenter
            }
            M3.M3Label {
                text: root.muted && root.kind === "volume" ? qsTr("Muted") : qsTr("%1%").arg(root.percent)
                scale: "labelLarge"
                textColor: M3.M3Theme.color("inverseOnSurface")
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    Timer { id: hideTimer; interval: 1400; onTriggered: root.shown = false }
}