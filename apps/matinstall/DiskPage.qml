import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Materialized as M3

Item {
    id: page
    property var wizard

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            M3.M3Label {
                text: qsTr("Choose the disk to install onto")
                scale: "headlineSmall"
                emphasized: true
                Layout.fillWidth: true
            }
            M3.M3TextButton {
                text: qsTr("Refresh")
                Accessible.name: qsTr("Refresh disk list")
                onClicked: installer.enumerateDisks()
            }
        }
        M3.M3Label {
            Layout.fillWidth: true
            text: qsTr("Only real, unmounted whole disks are listed. The live media, loop devices, zram and optical drives are excluded automatically.")
            scale: "bodyMedium"
            wrapMode: Text.WordWrap
            textColor: M3.M3Theme.color("onSurfaceVariant")
        }

        ListView {
            id: diskList
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 8
            model: installer.disks
            ScrollBar.vertical: ScrollBar {}
            delegate: Rectangle {
                id: row
                width: diskList.width
                height: 76
                radius: M3.M3Theme.radius("medium")
                readonly property bool selected: wizard.selectedDisk === modelData.path
                color: selected ? M3.M3Theme.color("primaryContainer") : M3.M3Theme.color("surfaceContainerLow")
                border.width: selected ? 2 : 0
                border.color: M3.M3Theme.color("primary")
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        wizard.selectedDisk = modelData.path
                        wizard.selectedDiskInfo = modelData
                    }
                }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 16; anchors.rightMargin: 16
                    spacing: 12
                    M3.M3RadioButton {
                        autoExclusive: false
                        checked: row.selected
                        Accessible.name: qsTr("Select %1").arg(modelData.path)
                        onClicked: {
                            wizard.selectedDisk = modelData.path
                            wizard.selectedDiskInfo = modelData
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        M3.M3Label {
                            text: modelData.path + (modelData.model.length > 0 ? "  ·  " + modelData.model : "")
                            scale: "titleMedium"
                            emphasized: row.selected
                        }
                        M3.M3Label {
                            text: installer.formatSize(modelData.sizeBytes) +
                                  (modelData.transport.length > 0 ? "  ·  " + modelData.transport : "")
                            scale: "bodySmall"
                            textColor: row.selected ? M3.M3Theme.color("onPrimaryContainer") : M3.M3Theme.color("onSurfaceVariant")
                        }
                    }
                }
            }
        }

        M3.M3Label {
            Layout.fillWidth: true
            visible: installer.disks.length === 0
            text: qsTr("No eligible disks found. Attach a target disk (in a VM: add a virtual disk), then press Refresh. Disks that are mounted or part of the live media are hidden for safety.")
            scale: "bodyMedium"
            wrapMode: Text.WordWrap
            textColor: M3.M3Theme.color("error")
        }
    }
}