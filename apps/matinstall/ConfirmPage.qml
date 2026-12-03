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
            bottomPadding: 48
            spacing: 20

            M3.M3Label {
                text: qsTr("Confirm installation")
                scale: "headlineSmall"
                emphasized: true
            }

            Rectangle {
                width: parent.width
                implicitHeight: warningColumn.implicitHeight + 32
                radius: M3.M3Theme.radius("medium")
                color: M3.M3Theme.color("errorContainer")
                Column {
                    id: warningColumn
                    anchors.left: parent.left; anchors.right: parent.right
                    anchors.top: parent.top; anchors.margins: 16
                    spacing: 8
                    M3.M3Label {
                        width: parent.width
                        text: qsTr("This erases the entire disk")
                        scale: "titleMedium"
                        emphasized: true
                        textColor: M3.M3Theme.color("onErrorContainer")
                    }
                    M3.M3Label {
                        width: parent.width
                        text: wizard.selectedDiskInfo
                              ? qsTr("All partitions and files on %1 (%2, %3) will be permanently destroyed. This cannot be undone.")
                                .arg(wizard.selectedDisk)
                                .arg(wizard.selectedDiskInfo.model.length > 0 ? wizard.selectedDiskInfo.model : qsTr("unknown model"))
                                .arg(installer.formatSize(wizard.selectedDiskInfo.sizeBytes))
                              : qsTr("All partitions and files on %1 will be permanently destroyed. This cannot be undone.").arg(wizard.selectedDisk)
                        scale: "bodyMedium"
                        wrapMode: Text.WordWrap
                        textColor: M3.M3Theme.color("onErrorContainer")
                    }
                }
            }

            M3.M3Card {
                width: parent.width
                tone: "outlined"
                Column {
                    width: parent.width
                    spacing: 6
                    M3.M3Label { text: qsTr("Disk: %1").arg(wizard.selectedDisk); scale: "bodyMedium" }
                    M3.M3Label { text: qsTr("Filesystem: %1").arg(wizard.optFs); scale: "bodyMedium" }
                    M3.M3Label { text: qsTr("Firmware: %1").arg(installer.firmware); scale: "bodyMedium" }
                    M3.M3Label { text: qsTr("Hostname: %1").arg(wizard.optHostname); scale: "bodyMedium" }
                    M3.M3Label { text: qsTr("User: %1").arg(wizard.optUsername); scale: "bodyMedium" }
                }
            }

            M3.M3Checkbox {
                id: eraseCheck
                text: qsTr("I understand this erases the selected disk")
                Accessible.name: qsTr("I understand this erases the selected disk")
                onCheckedChanged: installer.confirmed = checked
            }

            M3.M3TextField {
                id: adminField
                width: Math.min(parent.width, 480)
                visible: !installer.runningAsRoot
                label: qsTr("Live session password (for sudo)")
                placeholderText: "materialized"
                echoMode: TextInput.Password
                supportingText: qsTr("Password of the live user; passed to sudo over stdin only, never logged. Leave empty to try passwordless sudo.")
                Accessible.name: qsTr("Live session password for sudo")
            }

            M3.M3Label {
                width: parent.width
                visible: installer.installError.length > 0
                text: installer.installError
                scale: "bodyMedium"
                wrapMode: Text.WordWrap
                textColor: M3.M3Theme.color("error")
            }

            M3.M3Button {
                text: qsTr("Install")
                enabled: eraseCheck.checked && !installer.installing
                Accessible.name: qsTr("Install Materialized Linux, erasing the selected disk")
                onClicked: {
                    installer.confirmed = true
                    // install() refuses synchronously when a gate fails; a real
                    // run reports through finished() once the worker ends.
                    if (installer.install(adminField.text) && installer.installing) {
                        wizard.step = 5
                    }
                }
            }
        }
    }
}