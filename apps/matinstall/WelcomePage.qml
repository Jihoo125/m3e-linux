import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Materialized as M3

Item {
    id: page
    property var wizard

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth
        Column {
            width: page.width - 64
            x: 32
            topPadding: 32
            bottomPadding: 32
            spacing: 20

            M3.M3Label {
                text: qsTr("Welcome to Materialized Linux")
                scale: "headlineMedium"
                emphasized: true
            }
            M3.M3Label {
                width: parent.width
                text: qsTr("You are running a live session: the whole desktop is loaded from the ISO into memory. Nothing on your disks is touched while you try it out.")
                scale: "bodyLarge"
                wrapMode: Text.WordWrap
                textColor: M3.M3Theme.color("onSurfaceVariant")
            }

            M3.M3Card {
                width: parent.width
                tone: "filled"
                Column {
                    width: parent.width
                    spacing: 12
                    M3.M3Label {
                        text: qsTr("Before you install")
                        scale: "titleMedium"
                        emphasized: true
                    }
                    M3.M3Label {
                        width: parent.width
                        text: qsTr("• Installing replaces the partition table and erases every file on the disk you choose.")
                        scale: "bodyMedium"
                        wrapMode: Text.WordWrap
                    }
                    M3.M3Label {
                        width: parent.width
                        text: qsTr("• Back up anything you want to keep before continuing.")
                        scale: "bodyMedium"
                        wrapMode: Text.WordWrap
                    }
                    M3.M3Label {
                        width: parent.width
                        text: qsTr("• The live USB/ISO itself is never offered as a target, and nothing is written until you explicitly confirm on the Confirm page.")
                        scale: "bodyMedium"
                        wrapMode: Text.WordWrap
                    }
                    M3.M3Label {
                        width: parent.width
                        text: qsTr("• Every step shown later is a real dry-run plan from the installer engine; passwords are redacted from all logs.")
                        scale: "bodyMedium"
                        wrapMode: Text.WordWrap
                    }
                }
            }

            M3.M3Label {
                width: parent.width
                text: installer.sourcePath.length > 0
                      ? qsTr("Live image detected: %1").arg(installer.sourcePath)
                      : qsTr("No live SquashFS image was detected. Boot the live ISO (or set MATINSTALL_SOURCE) before installing.")
                scale: "bodySmall"
                wrapMode: Text.WordWrap
                textColor: installer.sourcePath.length > 0 ? M3.M3Theme.color("onSurfaceVariant") : M3.M3Theme.color("error")
            }
            M3.M3Label {
                text: qsTr("Press Next to choose a disk.")
                scale: "bodyMedium"
                textColor: M3.M3Theme.color("onSurfaceVariant")
            }
        }
    }
}