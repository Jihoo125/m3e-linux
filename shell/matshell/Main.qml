import QtQuick
import QtQuick.Controls
import Materialized as M3

Item {
    id: root
    width: 1280
    height: 800

    property bool launcherVisible: false
    property bool quickSettingsVisible: false
    property bool notificationsVisible: false
    property string wallpaper: applicationModel.wallpaper
    // The first status poll only establishes the baseline; the OSD appears
    // for workspace changes after that (not once at session startup).
    property bool workspaceOsdArmed: false

    Rectangle { anchors.fill: parent; color: M3.M3Theme.color("background") }
    Image {
        id: wallpaperImage
        anchors.fill: parent
        source: root.wallpaper
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        opacity: 0.45
        visible: status === Image.Ready
    }
    Rectangle {
        anchors.fill: parent
        color: M3.M3Theme.color("background")
        opacity: wallpaperImage.status === Image.Ready ? 0.35 : 1.0
    }

    // Interactive desktop background. matshell is an xdg-toplevel surface, so
    // matcomp already routes pointer enter/button/motion to it (hit_test ->
    // wlr_seat_pointer_notify_*); this area is what consumes the events.
    // Declared below the dock/panel/overlays so those keep their own input.
    MouseArea {
        id: desktopArea
        objectName: "desktopArea"
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: (mouse) => {
            if (mouse.button === Qt.RightButton) {
                // Prefer the OVERLAY surface so the menu renders above app
                // windows; fall back to the in-scene menu when unavailable.
                if (typeof layerShell !== "undefined" && layerShell && layerShell.hasOverlay())
                    layerShell.openDesktopMenu(mouse.x, mouse.y)
                else
                    desktopMenu.openAt(mouse.x, mouse.y)
            } else {
                desktopMenu.close()
                if (typeof layerShell !== "undefined" && layerShell) layerShell.closeDesktopMenu()
                root.quickSettingsVisible = false
                root.notificationsVisible = false
            }
        }
        onDoubleClicked: (mouse) => {
            if (mouse.button === Qt.LeftButton) {
                desktopMenu.close()
                if (typeof layerShell !== "undefined" && layerShell) layerShell.closeDesktopMenu()
                root.launcherVisible = true
            }
        }
    }

    Row {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: 24
        anchors.bottomMargin: 24
        spacing: 12
        Repeater {
            model: [
                { name: qsTr("Files"), exec: "matfiles" },
                { name: qsTr("Monitor"), exec: "matsysmon" },
                { name: qsTr("Gallery"), exec: "matgallery" },
                { name: qsTr("Settings"), exec: "matsettings" },
                { name: qsTr("Editor"), exec: "mattext" },
                { name: qsTr("Calculator"), exec: "matcalc" },
                { name: qsTr("Terminal"), exec: "matterminal" },
                { name: qsTr("Images"), exec: "matview" },
                { name: qsTr("Calendar"), exec: "matcal" },
                { name: qsTr("Screenshot"), exec: "matshot" },
                { name: qsTr("Browser"), exec: "matbrowser" }
            ]
            delegate: M3.M3Button {
                text: modelData.name
                containerColor: M3.M3Theme.color("surfaceContainerHigh")
                contentColor: M3.M3Theme.color("onSurface")
                onClicked: applicationModel.launchByName(modelData.exec)
            }
        }
    }

    M3.M3Label {
        anchors.centerIn: parent
        text: qsTr("Materialized Linux")
        scale: "displayMedium"
        textColor: M3.M3Theme.color("onSurface")
        visible: !root.launcherVisible
    }

    Panel {
        id: panel
        anchors.left: parent.left; anchors.right: parent.right; anchors.top: parent.top
        onLauncherRequested: root.launcherVisible = !root.launcherVisible
        onQuickSettingsRequested: root.quickSettingsVisible = !root.quickSettingsVisible
        onNotificationsRequested: root.notificationsVisible = !root.notificationsVisible
    }

    Launcher {
        id: launcher
        objectName: "launcher"
        anchors.left: parent.left; anchors.right: parent.right
        anchors.top: panel.bottom; anchors.bottom: parent.bottom
        visible: root.launcherVisible
        onDismissed: root.launcherVisible = false
    }
    QuickSettings {
        anchors.right: parent.right; anchors.top: panel.bottom; anchors.bottom: parent.bottom
        visible: root.quickSettingsVisible
        onDismissed: root.quickSettingsVisible = false
    }
    NotificationCenter {
        anchors.right: parent.right; anchors.top: panel.bottom; anchors.bottom: parent.bottom
        visible: root.notificationsVisible
        onDismissed: root.notificationsVisible = false
    }

    DesktopMenu { id: desktopMenu }
    WorkspaceOsd { id: workspaceOsd }

    Connections {
        target: workspaces
        function onCurrentChanged() {
            if (root.workspaceOsdArmed) {
                if (typeof layerShell !== "undefined" && layerShell && layerShell.hasOverlay())
                    layerShell.showWorkspaceOsd(workspaces.current + 1)
                else
                    workspaceOsd.show(workspaces.current + 1)
            }
            root.workspaceOsdArmed = true
        }
    }
}
