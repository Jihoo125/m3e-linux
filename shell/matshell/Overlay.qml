import QtQuick
import Materialized as M3

// Overlay-layer surface content: the desktop context menu and workspace OSD,
// rendered ABOVE application windows. matshell presents this as a second
// wlr-layer-shell OVERLAY surface (the background shell surface is occluded by
// apps). The main shell forwards open/close requests here via the shared
// LayerShell backend; pointer events on this surface are routed to this view.
//
// Geometry contract matches DesktopMenu.qml so the acceptance harness clicks
// land identically: menuWidth=280, padV=8, itemHeight=48, separatorHeight=9.
Item {
    id: root
    objectName: "overlayRoot"

    // The desktop menu instance (reuses the real DesktopMenu component).
    DesktopMenu { id: desktopMenu }
    WorkspaceOsd { id: workspaceOsd }
    VolumeOsd { id: volumeOsd; kind: "volume" }
    VolumeOsd { id: brightnessOsd; objectName: "brightnessOsd"; kind: "brightness"; y: parent.height - 180 }

    // Clicking bare overlay area (outside the menu) dismisses it. The overlay
    // surface only receives pointer events where it is the topmost surface;
    // over app windows the compositor routes to the app instead.
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        onClicked: (mouse) => {
            if (mouse.button === Qt.LeftButton) desktopMenu.close()
        }
    }

    Connections {
        target: workspaces
        function onCurrentChanged() {
            if (root.osdArmed) workspaceOsd.show(workspaces.current + 1)
            root.osdArmed = true
        }
    }
    property bool osdArmed: false

    // Real volume/brightness OSD driven by DeviceBackend property changes.
    Connections {
        target: devices
        function onVolumeChanged() { volumeOsd.show(devices.volume, devices.muted) }
        function onMutedChanged() { volumeOsd.show(devices.volume, devices.muted) }
        function onBrightnessChanged() { brightnessOsd.show(devices.brightness, false) }
    }
}