import QtQuick
import Materialized as M3

// Right-click context menu for the desktop background, rendered IN-SCENE.
//
// matshell presents itself as a wlr-layer-shell background surface in the live
// session. Qt Quick Controls Menu/Popup creates a separate popup window, which
// cannot be parented to a layer-shell surface — so a Controls Menu never shows
// live. This menu is therefore a plain in-scene overlay (no popup), styled with
// M3 tokens, that lives inside the shell surface.
//
// Geometry is defined by named constants. The acceptance harness right-clicks
// on bare wallpaper and expects:
//   menuX = min(cursorX+8, W-280); menuY = min(cursorY+8, H-409)
//   entry centers = menuX+140, menuY+8+index*48(+9 after the separator)+24
//
// NOTE: because the shell is a background layer, the menu is occluded by app
// windows that overlap it; the harness clicks entries over bare wallpaper.
// Moving the menu to a dedicated overlay layer is a follow-up (see roadmap).
Item {
    id: root
    objectName: "desktopMenu"

    readonly property int menuWidth: 280
    readonly property int padV: 8
    readonly property int itemHeight: 48
    readonly property int separatorHeight: 9
    readonly property int menuHeight: padV * 2 + 8 * itemHeight + separatorHeight // 409

    width: menuWidth
    height: menuHeight
    visible: false
    z: 100

    function openAt(x, y) {
        root.x = Math.max(0, Math.min(x + 8, parent.width - menuWidth))
        root.y = Math.max(0, Math.min(y + 8, parent.height - menuHeight))
        visible = true
    }
    function close() { visible = false }

    function launch(exec) {
        root.close()
        if (!applicationModel.launchByName(exec)) {
            notificationServer.notify("Materialized Shell", 0, "",
                qsTr("Application not available"),
                qsTr("%1 is not installed on this system yet.").arg(exec), [], {}, 4000)
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: M3.M3Theme.radius("small")
        color: M3.M3Theme.color("surfaceContainer")
        border.width: 1
        border.color: M3.M3Theme.color("outlineVariant")
    }

    Column {
        x: 0; y: root.padV
        width: parent.width

        component Entry: Item {
            property string text
            property string exec
            width: root.menuWidth
            height: root.itemHeight
            objectName: "menuEntry" + text
            Rectangle {
                anchors.fill: parent
                color: entryMa.containsMouse ? M3.M3Theme.color("surfaceContainerHigh") : "transparent"
            }
            M3.M3Label {
                anchors.verticalCenter: parent.verticalCenter
                x: 16
                text: parent.text
                scale: "bodyLarge"
                textColor: M3.M3Theme.color("onSurface")
            }
            MouseArea {
                id: entryMa
                anchors.fill: parent
                hoverEnabled: true
                onClicked: root.launch(parent.exec)
            }
        }

        Entry { text: qsTr("Terminal"); exec: "matterminal" }
        Entry { text: qsTr("Browser"); exec: "matbrowser" }
        Entry { text: qsTr("Files"); exec: "matfiles" }
        Entry { text: qsTr("Settings"); exec: "matsettings" }
        Entry { text: qsTr("Screenshot"); exec: "matshot" }
        Entry { text: qsTr("Calendar"); exec: "matcal" }
        Item {
            width: root.menuWidth; height: root.separatorHeight
            Rectangle { anchors.centerIn: parent; width: parent.width - 16; height: 1; color: M3.M3Theme.color("outlineVariant") }
        }
        Entry { text: qsTr("Install Materialized Linux"); exec: "matinstall" }
        Entry { text: qsTr("Change wallpaper…"); exec: "matsettings" }
    }
}
