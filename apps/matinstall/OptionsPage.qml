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
            spacing: 24

            M3.M3Label {
                text: qsTr("Set up your system")
                scale: "headlineSmall"
                emphasized: true
            }

            M3.M3TextField {
                id: hostnameField
                width: Math.min(parent.width, 480)
                label: qsTr("Hostname")
                text: wizard.optHostname
                onTextEdited: wizard.optHostname = text
                errorText: text.length > 0 && !wizard.hostnameValid
                           ? qsTr("Letters, digits and hyphens; labels separated by dots") : ""
                Accessible.name: qsTr("Hostname")
            }
            M3.M3TextField {
                id: usernameField
                width: Math.min(parent.width, 480)
                label: qsTr("Username")
                placeholderText: "iris"
                text: wizard.optUsername
                onTextEdited: wizard.optUsername = text
                errorText: text.length > 0 && !wizard.usernameValid
                           ? qsTr("Start with a lowercase letter; lowercase letters, digits, _ and - only (max 32)") : ""
                Accessible.name: qsTr("Username")
            }
            M3.M3TextField {
                id: passwordField
                width: Math.min(parent.width, 480)
                label: qsTr("Password")
                echoMode: TextInput.Password
                text: wizard.optPassword
                onTextEdited: wizard.optPassword = text
                errorText: text.length > 0 && text.length < 8 ? qsTr("At least 8 characters") : ""
                supportingText: qsTr("Used for login and sudo. Never shown in logs.")
                Accessible.name: qsTr("Password")
            }
            M3.M3TextField {
                id: password2Field
                width: Math.min(parent.width, 480)
                label: qsTr("Repeat password")
                echoMode: TextInput.Password
                text: wizard.optPassword2
                onTextEdited: wizard.optPassword2 = text
                errorText: text.length > 0 && text !== wizard.optPassword ? qsTr("Passwords do not match") : ""
                Accessible.name: qsTr("Repeat password")
            }

            Column {
                spacing: 8
                M3.M3Label { text: qsTr("Root filesystem"); scale: "titleMedium"; emphasized: true }
                M3.M3RadioButton {
                    text: qsTr("ext4 (recommended default)")
                    checked: wizard.optFs === "ext4"
                    onClicked: wizard.optFs = "ext4"
                    Accessible.name: qsTr("Use ext4 filesystem")
                }
                M3.M3RadioButton {
                    text: qsTr("Btrfs (subvolumes @, @home, @var_log, read-only @snapshots)")
                    checked: wizard.optFs === "btrfs"
                    onClicked: wizard.optFs = "btrfs"
                    Accessible.name: qsTr("Use Btrfs filesystem")
                }
            }

            M3.M3Card {
                width: parent.width
                tone: "outlined"
                Row {
                    spacing: 12
                    M3.M3Label {
                        text: qsTr("Detected firmware:")
                        scale: "bodyMedium"
                        textColor: M3.M3Theme.color("onSurfaceVariant")
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    M3.M3Label {
                        text: installer.firmware === "uefi" ? qsTr("UEFI (512 MiB EFI system partition + GRUB x86_64-efi)")
                                                           : qsTr("BIOS (1 MiB bios_grub partition + GRUB i386-pc)")
                        scale: "bodyMedium"
                        emphasized: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }
        }
    }
}