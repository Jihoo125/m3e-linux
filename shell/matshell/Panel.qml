import QtQuick
import Materialized as M3

Rectangle {
    id: root
    height: 56
    color: M3.M3Theme.color("surfaceContainer")
    signal launcherRequested()
    signal quickSettingsRequested()
    signal notificationsRequested()

    Timer {
        interval: 1000
        running: true
        repeat: true
        onTriggered: clock.time = new Date()
    }
    Row {
        anchors.left: parent.left; anchors.leftMargin: 12; anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        M3.M3IconButton {
            text: "◈"
            selected: true
            Accessible.name: qsTr("Open application launcher")
            onClicked: root.launcherRequested()
        }
        // Real workspace switcher, driven by matcompctl through WorkspaceClient.
        // Hidden entirely while the control CLI is unavailable (dev host).
        Row {
            id: workspaceRow
            objectName: "workspaceChips"
            visible: workspaces.available
            spacing: 4
            anchors.verticalCenter: parent.verticalCenter
            property var chipSpring: M3.M3Theme.spring("spatialFast")
            M3.M3Label {
                text: qsTr("Workspace %1").arg(Math.max(0, workspaces.current) + 1)
                scale: "labelMedium"
                textColor: M3.M3Theme.color("onSurfaceVariant")
                anchors.verticalCenter: parent.verticalCenter
            }
            Repeater {
                model: workspaces.count
                delegate: M3.M3Chip {
                    text: String(index + 1)
                    kind: "assist"
                    checked: index === workspaces.current
                    scale: checked ? 1.0 : 0.92
                    Behavior on scale {
                        // Bounded overshoot easing: SpringAnimation with the
                        // spatialFast token (spring 1400, damping 0.6) diverges
                        // numerically on scale factors, exploding the chip to
                        // screen-covering size and swallowing desktop clicks.
                        NumberAnimation { duration: 220; easing.type: Easing.OutBack; easing.overshoot: 1.4 }
                    }
                    Accessible.name: qsTr("Switch to workspace %1").arg(index + 1)
                    onClicked: workspaces.switchTo(index)
                }
            }
        }
    }
    M3.M3Label {
        id: clock
        property date time: new Date()
        anchors.centerIn: parent
        scale: "labelLarge"
        text: Qt.formatDateTime(clock.time, "ddd MMM d  hh:mm")
    }
    Row {
        anchors.right: parent.right; anchors.rightMargin: 12; anchors.verticalCenter: parent.verticalCenter
        spacing: 8
        M3.M3Label { text: qsTr("Wi-Fi"); scale: "labelMedium"; anchors.verticalCenter: parent.verticalCenter }
        M3.M3IconButton {
            text: notificationServer ? (notificationServer.doNotDisturb ? "◌" : "●") : "●"
            Accessible.name: qsTr("Notification center")
            onClicked: root.notificationsRequested()
        }
        M3.M3IconButton {
            text: "⋮"
            Accessible.name: qsTr("Quick settings")
            onClicked: root.quickSettingsRequested()
        }
    }
}
